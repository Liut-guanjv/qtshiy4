#pragma once

#include <QJsonObject>
#include <QObject>
#include <QSemaphore>

class QTcpSocket;

// 一条客户端连接的会话对象。它和 QTcpSocket 一起被移动到工作线程，
// 因此 readyRead 槽在该线程里执行；对外通信只用信号（自动排队）。
class ClientSession : public QObject
{
    Q_OBJECT
public:
    explicit ClientSession(quint64 id, QObject *parent = nullptr);
    ~ClientSession() override;

    quint64 id() const { return m_id; }
    QString peer() const;

public slots:
    void start(QTcpSocket *socket);          // 在工作线程里调用
    void writeLine(const QByteArray &line);  // 由主线程通过排队调用

signals:
    void message(quint64 id, QJsonObject obj);
    void closed(quint64 id, QString reason);
    void note(quint64 id, QString text);     // 供服务器日志

private slots:
    void onReadyRead();
    void onDisconnected();
    void onBytesWritten();

private:
    quint64 m_id = 0;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QSemaphore m_gate{64};   // 限流：最多 64 条待发消息，防止慢客户端拖垮服务器
    int m_pending = 0;
    bool m_closed = false;
};
