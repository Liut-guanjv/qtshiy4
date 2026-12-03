#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTcpServer>

class SessionPool;

// 服务器业务核心：维护连接、用户表、广播与私聊转发，并产生日志
class ServerCore : public QObject
{
    Q_OBJECT
public:
    explicit ServerCore(QObject *parent = nullptr);
    ~ServerCore() override;

    bool start(quint16 port);
    void stop();
    bool running() const { return m_server.isListening(); }
    quint16 port() const { return m_server.serverPort(); }
    QStringList users() const;

signals:
    void logLine(QString time, QString text);
    void usersChanged(QStringList users);
    void statsChanged(int users, int sessions);
    void stateChanged(bool running);

private slots:
    void onNewConnection();
    void onMessage(quint64 id, QJsonObject obj);
    void onClosed(quint64 id, QString reason);
    void onNote(quint64 id, QString text);

private:
    void handleLogin(quint64 id, const QJsonObject &obj);
    void handleChat(quint64 id, const QJsonObject &obj, bool priv);
    void dropUser(quint64 id, const QString &reason, bool notify);
    void broadcast(const QJsonObject &obj, quint64 except = 0);
    void sendTo(quint64 id, const QJsonObject &obj);
    void pushUserList();
    void log(const QString &text);
    bool nameTaken(const QString &name) const;

    QTcpServer m_server;
    SessionPool *m_pool = nullptr;
    quint64 m_nextId = 1;
    QHash<quint64, QString> m_nameById;
    QHash<quint64, QString> m_peerById;
};
