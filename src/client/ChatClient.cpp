#include "ChatClient.h"

#include "chatprotocol.h"

#include <QJsonArray>
#include <QTimer>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);

    m_heartbeat = new QTimer(this);
    m_heartbeat->setInterval(chat::kHeartbeatMs);
    connect(m_heartbeat, &QTimer::timeout, this, &ChatClient::onHeartbeat);
}

void ChatClient::connectTo(const QString &host, quint16 port, const QString &nickname)
{
    m_nick = nickname;
    m_joined = false;
    m_manualClose = false;
    m_buffer.clear();
    m_socket.abort();
    m_socket.connectToHost(host, port);
}

bool ChatClient::connected() const
{
    return m_joined && m_socket.state() == QAbstractSocket::ConnectedState;
}

void ChatClient::onConnected()
{
    m_heartbeat->start();
    send(QJsonObject{{"kind", "login"}, {"username", m_nick}});
}

void ChatClient::onReadyRead()
{
    m_buffer += m_socket.readAll();
    if (m_buffer.size() > 1024 * 1024) {
        emit errorMessage("收到的数据异常，已断开连接");
        m_socket.abort();
        return;
    }

    int idx;
    while ((idx = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        if (line.trimmed().isEmpty())
            continue;

        QJsonObject obj;
        if (!chat::decode(line, &obj))
            continue;

        const QString kind = obj.value("kind").toString();
        if (kind == "welcome") {
            m_joined = true;
            QStringList users;
            for (const auto &v : obj.value("users").toArray())
                users << v.toString();
            emit welcome(users);
            emit connectionChanged(true, QStringLiteral("已连接，昵称 %1").arg(m_nick));
        } else if (kind == "userlist") {
            QStringList users;
            for (const auto &v : obj.value("users").toArray())
                users << v.toString();
            emit userListChanged(users);
        } else if (kind == "message") {
            emit chatMessage(obj.value("from").toString(), obj.value("text").toString(),
                             obj.value("time").toString(), false, QString());
        } else if (kind == "private") {
            emit chatMessage(obj.value("from").toString(), obj.value("text").toString(),
                             obj.value("time").toString(), true, obj.value("to").toString());
        } else if (kind == "system") {
            emit systemMessage(obj.value("text").toString());
        } else if (kind == "error") {
            emit errorMessage(obj.value("text").toString());
        }
    }
}

void ChatClient::onDisconnected()
{
    m_heartbeat->stop();
    const bool wasJoined = m_joined;
    m_joined = false;
    if (!m_manualClose)
        emit connectionChanged(false, wasJoined ? "与服务器的连接已断开" : "无法连接到服务器");
}

void ChatClient::onHeartbeat()
{
    if (m_socket.state() == QAbstractSocket::ConnectedState)
        send(QJsonObject{{"kind", "ping"}});
}

void ChatClient::sendChat(const QString &text)
{
    if (!connected() || text.trimmed().isEmpty())
        return;
    send(QJsonObject{{"kind", "message"}, {"text", text}});
}

void ChatClient::sendPrivate(const QString &to, const QString &text)
{
    if (!connected() || to.isEmpty() || text.trimmed().isEmpty())
        return;
    send(QJsonObject{{"kind", "private"}, {"to", to}, {"text", text}});
}

void ChatClient::leave()
{
    m_manualClose = true;
    if (m_socket.state() == QAbstractSocket::ConnectedState) {
        send(QJsonObject{{"kind", "logout"}});
        m_socket.flush();
        m_socket.disconnectFromHost();
    }
    m_heartbeat->stop();
    m_joined = false;
}

void ChatClient::send(const QJsonObject &obj)
{
    if (m_socket.state() != QAbstractSocket::ConnectedState)
        return;
    m_socket.write(chat::encode(obj));
}
