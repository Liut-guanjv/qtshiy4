#include "ClientSession.h"

#include "chatprotocol.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QTcpSocket>

ClientSession::ClientSession(quint64 id, QObject *parent)
    : QObject(parent), m_id(id)
{
}

ClientSession::~ClientSession()
{
    // socket 在 start() 里已 setParent(this)，会随会话一起销毁；
    // 这里只断开信号，避免 deleteLater 与父对象析构重复释放导致退出时崩溃。
    if (m_socket)
        m_socket->disconnect(this);
}

QString ClientSession::peer() const
{
    if (!m_socket)
        return {};
    return QStringLiteral("%1:%2")
        .arg(m_socket->peerAddress().toString())
        .arg(m_socket->peerPort());
}

void ClientSession::start(QTcpSocket *socket)
{
    m_socket = socket;
    m_socket->setParent(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientSession::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientSession::onDisconnected);
    connect(m_socket, &QTcpSocket::bytesWritten, this, &ClientSession::onBytesWritten);
    emit note(m_id, QStringLiteral("连接建立，对端 %1").arg(peer()));
}

void ClientSession::onReadyRead()
{
    if (!m_socket)
        return;
    m_buffer += m_socket->readAll();
    if (m_buffer.size() > 1024 * 1024) {   // 1MB 还没换行，视为异常客户端
        emit note(m_id, "单条消息超过 1MB，断开该连接");
        m_socket->disconnectFromHost();
        m_buffer.clear();
        return;
    }

    int idx;
    while ((idx = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        if (line.trimmed().isEmpty())
            continue;

        QJsonObject obj;
        if (!chat::decode(line, &obj)) {
            emit note(m_id, QStringLiteral("收到非法 JSON，已忽略：%1")
                                 .arg(QString::fromUtf8(line.left(60))));
            continue;
        }
        emit message(m_id, obj);
    }
}

void ClientSession::onBytesWritten()
{
    // 发送缓冲排空后归还信号量，形成有界队列
    if (m_socket && m_socket->bytesToWrite() == 0) {
        while (m_pending > 0) {
            --m_pending;
            m_gate.release();
        }
    }
}

void ClientSession::writeLine(const QByteArray &line)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    if (!m_gate.tryAcquire(1, 100)) {
        emit note(m_id, "发送队列已满，丢弃一条消息");
        return;
    }
    ++m_pending;
    m_socket->write(line);
}

void ClientSession::onDisconnected()
{
    if (m_closed)
        return;
    m_closed = true;
    emit closed(m_id, "客户端断开");
}
