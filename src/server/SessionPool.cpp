#include "SessionPool.h"

#include "ClientSession.h"
#include "chatprotocol.h"

#include <QTcpSocket>
#include <QThread>

SessionPool::SessionPool(int threadCount, QObject *parent)
    : QObject(parent)
{
    for (int i = 0; i < threadCount; ++i) {
        auto *t = new QThread(this);
        t->setObjectName(QStringLiteral("session-%1").arg(i + 1));
        t->start();
        m_threads << t;
    }
}

SessionPool::~SessionPool()
{
    closeAll();
    for (QThread *t : m_threads) {
        t->quit();
        t->wait(2000);
    }
}

void SessionPool::attach(QTcpSocket *socket, quint64 id)
{
    socket->setParent(nullptr);       // QTcpServer 给的 socket 默认挂在服务器上
    QThread *thread = m_threads.at(m_rr++ % m_threads.size());

    auto *session = new ClientSession(id);
    session->moveToThread(thread);
    socket->moveToThread(thread);

    connect(session, &ClientSession::message, this, &SessionPool::message,
            Qt::QueuedConnection);
    connect(session, &ClientSession::closed, this, &SessionPool::closed,
            Qt::QueuedConnection);
    connect(session, &ClientSession::note, this, &SessionPool::note,
            Qt::QueuedConnection);

    {
        QMutexLocker lock(&m_mutex);
        m_sessions.insert(id, session);
    }

    // start() 必须在工作线程里执行，才能让 socket 的 readyRead 在该线程分发
    QMetaObject::invokeMethod(session, [session, socket] { session->start(socket); },
                              Qt::QueuedConnection);
}

void SessionPool::send(quint64 id, const QJsonObject &obj)
{
    ClientSession *session = nullptr;
    {
        QMutexLocker lock(&m_mutex);
        session = m_sessions.value(id, nullptr);
    }
    if (!session)
        return;
    const QByteArray line = chat::encode(obj);
    QMetaObject::invokeMethod(session, [session, line] { session->writeLine(line); },
                              Qt::QueuedConnection);
}

void SessionPool::close(quint64 id, const QString &reason)
{
    Q_UNUSED(reason)
    ClientSession *session = nullptr;
    {
        QMutexLocker lock(&m_mutex);
        session = m_sessions.take(id);
    }
    if (session)
        QMetaObject::invokeMethod(session, [session] { session->deleteLater(); },
                                  Qt::QueuedConnection);
}

void SessionPool::closeAll()
{
    QList<ClientSession *> all;
    {
        QMutexLocker lock(&m_mutex);
        all = m_sessions.values();
        m_sessions.clear();
    }
    for (ClientSession *s : all)
        QMetaObject::invokeMethod(s, [s] { s->deleteLater(); }, Qt::QueuedConnection);
}
