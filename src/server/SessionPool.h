#pragma once

#include <QHash>
#include <QJsonObject>
#include <QMutex>
#include <QObject>
#include <QVector>

class ClientSession;
class QTcpSocket;
class QThread;

// 线程池：固定 N 个工作线程，每个连接按轮转分配到其中一个，
// 会话对象的 readyRead、解析、写回都在所属工作线程里完成。
class SessionPool : public QObject
{
    Q_OBJECT
public:
    explicit SessionPool(int threadCount, QObject *parent = nullptr);
    ~SessionPool() override;

    void attach(QTcpSocket *socket, quint64 id);
    void send(quint64 id, const QJsonObject &obj);
    void close(quint64 id, const QString &reason = {});
    void closeAll();
    int threadCount() const { return m_threads.size(); }

signals:
    void message(quint64 id, QJsonObject obj);
    void closed(quint64 id, QString reason);
    void note(quint64 id, QString text);

private:
    QVector<QThread *> m_threads;
    QHash<quint64, ClientSession *> m_sessions;
    QMutex m_mutex;
    int m_rr = 0;
};
