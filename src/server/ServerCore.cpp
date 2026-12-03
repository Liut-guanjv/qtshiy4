#include "ServerCore.h"

#include "SessionPool.h"
#include "chatprotocol.h"

#include <QDateTime>
#include <QHostAddress>
#include <QJsonArray>
#include <QTcpSocket>

ServerCore::ServerCore(QObject *parent)
    : QObject(parent)
{
    m_pool = new SessionPool(4, this);   // 4 个工作线程的线程池

    connect(&m_server, &QTcpServer::newConnection, this, &ServerCore::onNewConnection);
    connect(m_pool, &SessionPool::message, this, &ServerCore::onMessage);
    connect(m_pool, &SessionPool::closed, this, &ServerCore::onClosed);
    connect(m_pool, &SessionPool::note, this, &ServerCore::onNote);
}

ServerCore::~ServerCore()
{
    stop();
}

bool ServerCore::start(quint16 port)
{
    if (m_server.isListening())
        return true;
    if (!m_server.listen(QHostAddress::AnyIPv4, port)) {
        log(QStringLiteral("启动失败：%1").arg(m_server.errorString()));
        return false;
    }
    log(QStringLiteral("服务器已启动，监听 0.0.0.0:%1，工作线程 %2 个")
            .arg(m_server.serverPort()).arg(m_pool->threadCount()));
    emit stateChanged(true);
    emit statsChanged(0, 0);
    return true;
}

void ServerCore::stop()
{
    if (!m_server.isListening())
        return;
    // 先通知所有人，再断开，客户端才能显示「服务器已关闭」而不是莫名其妙的断线
    broadcast(QJsonObject{{"kind", "system"}, {"text", "服务器已关闭，请稍后重连"}});
    m_pool->closeAll();
    m_server.close();
    m_nameById.clear();
    m_peerById.clear();
    log("服务器已停止，所有连接已断开");
    emit stateChanged(false);
    emit usersChanged({});
    emit statsChanged(0, 0);
}

QStringList ServerCore::users() const
{
    QStringList list = m_nameById.values();
    list.sort(Qt::CaseInsensitive);
    return list;
}

bool ServerCore::nameTaken(const QString &name) const
{
    return m_nameById.values().contains(name, Qt::CaseInsensitive);
}

void ServerCore::onNewConnection()
{
    while (QTcpSocket *socket = m_server.nextPendingConnection()) {
        const quint64 id = m_nextId++;
        m_peerById.insert(id, QStringLiteral("%1:%2")
                                 .arg(socket->peerAddress().toString())
                                 .arg(socket->peerPort()));
        m_pool->attach(socket, id);
        log(QStringLiteral("新的用户连接上了（连接 #%1，来自 %2）").arg(id).arg(m_peerById.value(id)));
        emit statsChanged(m_nameById.size(), m_peerById.size());
    }
}

void ServerCore::onNote(quint64 id, QString text)
{
    Q_UNUSED(id)
    log(text);
}

void ServerCore::onMessage(quint64 id, QJsonObject obj)
{
    const QString kind = obj.value("kind").toString();
    if (kind == "login") {
        handleLogin(id, obj);
    } else if (kind == "message") {
        handleChat(id, obj, false);
    } else if (kind == "private") {
        handleChat(id, obj, true);
    } else if (kind == "ping") {
        sendTo(id, QJsonObject{{"kind", "pong"}});
    } else if (kind == "logout") {
        dropUser(id, "客户端主动退出", true);
    } else {
        log(QStringLiteral("连接 #%1 发来未知类型消息：%2").arg(id).arg(kind));
    }
}

void ServerCore::handleLogin(quint64 id, const QJsonObject &obj)
{
    const QString name = obj.value("username").toString().trimmed();
    if (name.isEmpty() || name.size() > 16) {
        sendTo(id, QJsonObject{{"kind", "error"}, {"text", "昵称不能为空且不超过 16 个字符"}});
        return;
    }
    if (nameTaken(name)) {
        sendTo(id, QJsonObject{{"kind", "error"}, {"text", "该昵称已被占用，请换一个"}});
        log(QStringLiteral("拒绝重名登录：%1（连接 #%2）").arg(name).arg(id));
        return;
    }

    m_nameById.insert(id, name);
    log(QStringLiteral("%1 加入了聊天室（连接 #%2，来自 %3）")
            .arg(name).arg(id).arg(m_peerById.value(id)));

    sendTo(id, QJsonObject{{"kind", "welcome"}, {"username", name},
                           {"users", QJsonArray::fromStringList(users())}});
    broadcast(QJsonObject{{"kind", "newuser"}, {"username", name}}, id);
    broadcast(QJsonObject{{"kind", "system"}, {"text", QStringLiteral("%1 加入了聊天室").arg(name)}}, id);
    pushUserList();
    emit statsChanged(m_nameById.size(), m_peerById.size());
}

void ServerCore::handleChat(quint64 id, const QJsonObject &obj, bool priv)
{
    const QString from = m_nameById.value(id);
    if (from.isEmpty()) {
        sendTo(id, QJsonObject{{"kind", "error"}, {"text", "请先登录再发送消息"}});
        return;
    }
    QString text = obj.value("text").toString();
    text = text.left(500);           // 单条消息上限，防止刷屏与超大包
    if (text.trimmed().isEmpty())
        return;

    if (!priv) {
        const QJsonObject msg{{"kind", "message"}, {"from", from}, {"text", text},
                              {"time", chat::nowText()}};
        const int n = m_nameById.size();
        broadcast(msg);
        log(QStringLiteral("%1 广播消息「%2」，已送达 %3 人").arg(from, text).arg(n));
        return;
    }

    const QString to = obj.value("to").toString();
    quint64 target = 0;
    for (auto it = m_nameById.constBegin(); it != m_nameById.constEnd(); ++it)
        if (it.value() == to)
            target = it.key();
    if (target == 0) {
        sendTo(id, QJsonObject{{"kind", "error"}, {"text", QStringLiteral("用户 %1 不在线").arg(to)}});
        return;
    }
    const QJsonObject msg{{"kind", "private"}, {"from", from}, {"to", to}, {"text", text},
                          {"time", chat::nowText()}};
    sendTo(id, msg);
    sendTo(target, msg);
    log(QStringLiteral("%1 → %2 私聊「%3」").arg(from, to, text));
}

void ServerCore::onClosed(quint64 id, QString reason)
{
    if (m_nameById.contains(id)) {
        dropUser(id, reason, true);
    } else if (m_peerById.contains(id)) {
        m_peerById.remove(id);
        log(QStringLiteral("未登录连接 #%1 断开（%2）").arg(id).arg(reason));
        emit statsChanged(m_nameById.size(), m_peerById.size());
    }
}

void ServerCore::dropUser(quint64 id, const QString &reason, bool notify)
{
    const QString name = m_nameById.take(id);
    m_peerById.remove(id);
    if (!name.isEmpty()) {
        log(QStringLiteral("%1 离开了聊天室（%2）").arg(name, reason));
        if (notify) {
            broadcast(QJsonObject{{"kind", "userleft"}, {"username", name}});
            broadcast(QJsonObject{{"kind", "system"},
                                  {"text", QStringLiteral("%1 离开了聊天室").arg(name)}});
        }
        pushUserList();
    }
    m_pool->close(id, reason);
    emit statsChanged(m_nameById.size(), m_peerById.size());
}

void ServerCore::broadcast(const QJsonObject &obj, quint64 except)
{
    for (auto it = m_peerById.constBegin(); it != m_peerById.constEnd(); ++it) {
        if (it.key() == except)
            continue;
        m_pool->send(it.key(), obj);
    }
}

void ServerCore::sendTo(quint64 id, const QJsonObject &obj)
{
    m_pool->send(id, obj);
}

void ServerCore::pushUserList()
{
    const QStringList list = users();
    broadcast(QJsonObject{{"kind", "userlist"}, {"users", QJsonArray::fromStringList(list)}});
    emit usersChanged(list);
}

void ServerCore::log(const QString &text)
{
    emit logLine(QDateTime::currentDateTime().toString("HH:mm:ss"), text);
}
