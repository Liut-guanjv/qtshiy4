#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>
#include <QStringList>

class QTimer;

// 客户端网络层：连接、登录、收发 JSON、心跳与断线通知
class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectTo(const QString &host, quint16 port, const QString &nickname);
    void sendChat(const QString &text);
    void sendPrivate(const QString &to, const QString &text);
    void leave();
    bool connected() const;
    QString nickname() const { return m_nick; }

signals:
    void welcome(QStringList users);
    void userListChanged(QStringList users);
    void chatMessage(QString from, QString text, QString time, bool priv, QString to);
    void systemMessage(QString text);
    void errorMessage(QString text);
    void connectionChanged(bool online, QString detail);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onHeartbeat();

private:
    void send(const QJsonObject &obj);

    QTcpSocket m_socket;
    QByteArray m_buffer;
    QTimer *m_heartbeat = nullptr;
    QString m_nick;
    bool m_joined = false;
    bool m_manualClose = false;
};
