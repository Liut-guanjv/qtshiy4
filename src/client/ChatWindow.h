#pragma once

#include <QWidget>

class ChatClient;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QTextBrowser;

class ChatWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ChatWindow(QWidget *parent = nullptr);

    void prefill(const QString &host, quint16 port, const QString &name);
    void login();
    void runDemo(int script);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    QWidget *buildLoginPage();
    QWidget *buildChatPage();

    void appendMessage(const QString &from, const QString &text, const QString &time,
                       bool priv, const QString &to, bool self);
    void appendSystem(const QString &text);
    void setUserList(const QStringList &users);
    void setPrivateTarget(const QString &name);

    ChatClient *m_client = nullptr;
    QStackedWidget *m_stack = nullptr;

    QLabel *m_stateLabel = nullptr;
    QLabel *m_dot = nullptr;

    QLineEdit *m_hostEdit = nullptr;
    QLineEdit *m_portEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLabel *m_loginHint = nullptr;
    QPushButton *m_loginBtn = nullptr;

    QTextBrowser *m_view = nullptr;
    QListWidget *m_users = nullptr;
    QLabel *m_userCount = nullptr;
    QLineEdit *m_input = nullptr;
    QPushButton *m_sendBtn = nullptr;
    QPushButton *m_quitBtn = nullptr;
    QLabel *m_targetLabel = nullptr;
    QPushButton *m_cancelPrivate = nullptr;

    QString m_privateTarget;
    QString m_room = QStringLiteral("吕泽凯的聊天室　2024414290228");
};
