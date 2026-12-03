#pragma once

#include <QWidget>

class ServerCore;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;

    void autoStart(quint16 port);
    void appendLog(const QString &time, const QString &text);

private:
    void buildUi();

    ServerCore *m_core = nullptr;
    QSpinBox *m_portBox = nullptr;
    QPushButton *m_toggle = nullptr;
    QLabel *m_stateLabel = nullptr;
    QLabel *m_dot = nullptr;
    QLabel *m_counts = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QTableWidget *m_users = nullptr;
};
