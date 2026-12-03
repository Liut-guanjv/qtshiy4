#include "ChatWindow.h"

#include "ChatClient.h"

#include <QCloseEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QStyle>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QString escaped(const QString &text)
{
    QString s = text.toHtmlEscaped();
    return s.replace("\n", "<br>");
}

} // namespace

ChatWindow::ChatWindow(QWidget *parent)
    : QWidget(parent)
{
    m_client = new ChatClient(this);
    buildUi();

    connect(m_client, &ChatClient::welcome, this, [this](const QStringList &users) {
        setUserList(users);
        m_stack->setCurrentIndex(1);
        m_loginBtn->setEnabled(true);
        appendSystem(QStringLiteral("已进入聊天室，昵称：%1").arg(m_client->nickname()));
        m_input->setFocus();
    });
    connect(m_client, &ChatClient::userListChanged, this, &ChatWindow::setUserList);
    connect(m_client, &ChatClient::chatMessage, this,
            [this](const QString &from, const QString &text, const QString &time,
                   bool priv, const QString &to) {
                appendMessage(from, text, time, priv, to,
                              from == m_client->nickname());
            });
    connect(m_client, &ChatClient::systemMessage, this, &ChatWindow::appendSystem);
    connect(m_client, &ChatClient::errorMessage, this, [this](const QString &text) {
        if (m_stack->currentIndex() == 0) {
            m_loginHint->setText(text);
            m_loginBtn->setEnabled(true);
        } else {
            appendSystem(text);
        }
    });
    connect(m_client, &ChatClient::connectionChanged, this,
            [this](bool online, const QString &detail) {
                m_dot->setStyleSheet(online ? "color:#12b886;font-size:18px;"
                                            : "color:#ff8787;font-size:18px;");
                m_stateLabel->setText(online ? "在线" : "离线");
                if (online) {
                    m_loginHint->setText(detail);
                } else {
                    m_loginHint->setText(detail);
                    m_loginBtn->setEnabled(true);
                    if (m_stack->currentIndex() == 1) {
                        appendSystem(detail);
                        QTimer::singleShot(0, this, [this, detail] {
                            m_stack->setCurrentIndex(0);
                            m_loginHint->setStyleSheet("color:#e03131;");
                            m_loginHint->setText(detail);
                        });
                    }
                }
            });
}

void ChatWindow::buildUi()
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(880, 620);
    setMinimumSize(760, 520);
    setStyleSheet(R"(
        QWidget { font-family:"Microsoft YaHei UI","Microsoft YaHei"; font-size:13px; color:#1f2937; }
        #banner { background:#0f9d76; }
        #bannerTitle { color:#ffffff; font-size:22px; font-weight:700; }
        #page { background:#f6f8fb; }
        #card { background:#ffffff; border:1px solid #e3e9f2; border-radius:14px; }
        QLineEdit { border:1px solid #dfe5ee; border-radius:8px; padding:7px 10px; background:#fff; }
        QLineEdit:focus { border-color:#0f9d76; }
        QTextBrowser { background:#ffffff; border:1px solid #e3e9f2; border-radius:12px; padding:10px; }
        QListWidget { background:#ffffff; border:1px solid #e3e9f2; border-radius:12px; padding:4px; }
        QListWidget::item { padding:6px 8px; border-radius:6px; }
        QListWidget::item:selected { background:#e6f7f1; color:#0b5c46; }
        #primary { background:#0f9d76; color:#fff; border:none; border-radius:8px;
                   padding:9px 24px; font-weight:600; }
        #primary:hover { background:#0b8a67; }
        #primary:disabled { background:#9fd8c8; }
        #ghost { background:#ffffff; border:1px solid #dfe5ee; border-radius:8px; padding:9px 18px; }
        #ghost:hover { border-color:#0f9d76; color:#0f9d76; }
        #hint { color:#8494ab; font-size:12px; }
        #label { color:#5b6b82; }
    )");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 顶栏
    auto *banner = new QWidget;
    banner->setObjectName("banner");
    banner->setFixedHeight(84);
    auto *bl = new QHBoxLayout(banner);
    bl->setContentsMargins(26, 12, 26, 12);

    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto *title = new QLabel(m_room);
    title->setObjectName("bannerTitle");
    auto *sub = new QLabel(QStringLiteral("多线程聊天室 · 客户端"));
    sub->setStyleSheet("color:#d3f2e8;font-size:12px;");
    titles->addWidget(title);
    titles->addWidget(sub);
    bl->addLayout(titles);
    bl->addStretch();

    m_dot = new QLabel("●");
    m_dot->setStyleSheet("color:#ff8787;font-size:18px;");
    m_stateLabel = new QLabel("未连接");
    m_stateLabel->setStyleSheet("color:#ffffff;font-size:13px;");
    bl->addWidget(m_dot);
    bl->addWidget(m_stateLabel);
    root->addWidget(banner);

    m_stack = new QStackedWidget;
    m_stack->addWidget(buildLoginPage());
    m_stack->addWidget(buildChatPage());
    root->addWidget(m_stack, 1);
}

QWidget *ChatWindow::buildLoginPage()
{
    auto *page = new QWidget;
    page->setObjectName("page");
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(30, 40, 30, 40);
    lay->addStretch();

    auto *card = new QFrame;
    card->setObjectName("card");
    card->setFixedWidth(420);
    auto *cl = new QVBoxLayout(card);
    cl->setContentsMargins(30, 28, 30, 26);
    cl->setSpacing(14);

    auto *cardTitle = new QLabel("登录聊天室");
    cardTitle->setStyleSheet("font-size:18px;font-weight:700;color:#0f172a;");
    auto *cardSub = new QLabel("填写服务器地址与昵称，即可加入同一间聊天室");
    cardSub->setObjectName("hint");
    cl->addWidget(cardTitle);
    cl->addWidget(cardSub);

    auto *form = new QGridLayout;
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(12);

    m_hostEdit = new QLineEdit("127.0.0.1");
    m_portEdit = new QLineEdit("8899");
    m_portEdit->setFixedWidth(90);
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText("例如 wliu（不超过 16 个字符）");

    auto *hostLabel = new QLabel("服务器地址");
    hostLabel->setObjectName("label");
    auto *portLabel = new QLabel("端口");
    portLabel->setObjectName("label");
    auto *nameLabel = new QLabel("昵称");
    nameLabel->setObjectName("label");

    auto *addrRow = new QHBoxLayout;
    addrRow->setSpacing(8);
    addrRow->addWidget(m_hostEdit, 1);
    addrRow->addWidget(portLabel);
    addrRow->addWidget(m_portEdit);

    form->addWidget(hostLabel, 0, 0);
    form->addLayout(addrRow, 0, 1);
    form->addWidget(nameLabel, 1, 0);
    form->addWidget(m_nameEdit, 1, 1);
    form->setColumnStretch(1, 1);
    cl->addLayout(form);

    m_loginBtn = new QPushButton("登录聊天室");
    m_loginBtn->setObjectName("primary");
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    m_loginHint = new QLabel;
    m_loginHint->setObjectName("hint");
    m_loginHint->setWordWrap(true);
    cl->addWidget(m_loginBtn);
    cl->addWidget(m_loginHint);

    lay->addWidget(card, 0, Qt::AlignHCenter);
    lay->addStretch(2);

    connect(m_loginBtn, &QPushButton::clicked, this, &ChatWindow::login);
    connect(m_nameEdit, &QLineEdit::returnPressed, this, &ChatWindow::login);
    return page;
}

QWidget *ChatWindow::buildChatPage()
{
    auto *page = new QWidget;
    page->setObjectName("page");
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(20, 16, 20, 16);
    lay->setSpacing(12);

    auto *body = new QHBoxLayout;
    body->setSpacing(12);

    m_view = new QTextBrowser;
    m_view->setOpenLinks(false);
    body->addWidget(m_view, 3);

    auto *side = new QVBoxLayout;
    side->setSpacing(6);
    m_userCount = new QLabel("在线用户 (0)");
    m_userCount->setStyleSheet("font-weight:600;color:#374151;");
    m_users = new QListWidget;
    m_users->setFixedWidth(168);
    m_cancelPrivate = new QPushButton("取消私聊");
    m_cancelPrivate->setObjectName("ghost");
    m_cancelPrivate->setVisible(false);
    side->addWidget(m_userCount);
    side->addWidget(m_users, 1);
    side->addWidget(m_cancelPrivate);
    body->addLayout(side);
    lay->addLayout(body, 1);

    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(8);
    m_targetLabel = new QLabel("发送给：所有人");
    m_targetLabel->setObjectName("hint");
    m_targetLabel->setFixedWidth(150);
    m_input = new QLineEdit;
    m_input->setPlaceholderText("输入消息，回车发送");
    m_sendBtn = new QPushButton("发送");
    m_sendBtn->setObjectName("primary");
    m_sendBtn->setFixedWidth(88);
    m_quitBtn = new QPushButton("退出");
    m_quitBtn->setObjectName("ghost");
    m_quitBtn->setFixedWidth(78);

    inputRow->addWidget(m_targetLabel);
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(m_sendBtn);
    inputRow->addWidget(m_quitBtn);
    lay->addLayout(inputRow);

    connect(m_sendBtn, &QPushButton::clicked, this, [this] {
        const QString text = m_input->text().trimmed();
        if (text.isEmpty())
            return;
        if (m_privateTarget.isEmpty())
            m_client->sendChat(text);
        else
            m_client->sendPrivate(m_privateTarget, text);
        m_input->clear();
    });
    connect(m_input, &QLineEdit::returnPressed, m_sendBtn, &QPushButton::click);
    connect(m_quitBtn, &QPushButton::clicked, this, [this] {
        m_client->leave();
        appendSystem("已退出聊天室");
        m_stack->setCurrentIndex(0);
        m_loginHint->setText("已断开连接，可重新登录");
        m_loginBtn->setEnabled(true);
    });
    connect(m_users, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        const QString name = item->data(Qt::UserRole).toString();
        if (name == m_client->nickname())
            return;   // 不能私聊自己
        setPrivateTarget(name);
    });
    connect(m_cancelPrivate, &QPushButton::clicked, this, [this] {
        setPrivateTarget(QString());
    });
    return page;
}

void ChatWindow::prefill(const QString &host, quint16 port, const QString &name)
{
    m_hostEdit->setText(host);
    m_portEdit->setText(QString::number(port));
    m_nameEdit->setText(name);
}

void ChatWindow::login()
{
    const QString host = m_hostEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();
    bool ok = false;
    const int port = m_portEdit->text().toInt(&ok);
    if (host.isEmpty() || name.isEmpty() || !ok || port <= 0 || port > 65535) {
        m_loginHint->setStyleSheet("color:#e03131;");
        m_loginHint->setText("请填写有效的服务器地址、端口和昵称");
        return;
    }
    m_loginHint->setStyleSheet("color:#8494ab;");
    m_loginHint->setText(QStringLiteral("正在连接 %1:%2 …").arg(host).arg(port));
    m_loginBtn->setEnabled(false);
    m_client->connectTo(host, static_cast<quint16>(port), name);
}

void ChatWindow::setUserList(const QStringList &users)
{
    const QString keep = m_privateTarget;
    m_users->clear();
    for (const QString &u : users) {
        auto *item = new QListWidgetItem(u == m_client->nickname() ? u + "（我）" : u);
        item->setData(Qt::UserRole, u);
        m_users->addItem(item);
    }
    m_userCount->setText(QStringLiteral("在线用户 (%1)").arg(users.size()));
    if (!keep.isEmpty())
        setPrivateTarget(keep);
}

void ChatWindow::setPrivateTarget(const QString &name)
{
    m_privateTarget = name;
    if (name.isEmpty()) {
        m_targetLabel->setText("发送给：所有人");
        m_targetLabel->setStyleSheet("color:#8494ab;font-size:12px;");
        m_cancelPrivate->setVisible(false);
    } else {
        m_targetLabel->setText(QStringLiteral("私聊 → %1").arg(name));
        m_targetLabel->setStyleSheet("color:#0f9d76;font-size:12px;font-weight:600;");
        m_cancelPrivate->setVisible(true);
    }
}

void ChatWindow::appendSystem(const QString &text)
{
    m_view->append(QStringLiteral(
        "<p align='center' style='color:#94a3b8;font-size:11px;margin:8px 0;'>—— %1 ——</p>")
        .arg(escaped(text)));
}

void ChatWindow::appendMessage(const QString &from, const QString &text,
                               const QString &time, bool priv, const QString &to,
                               bool self)
{
    QString tag;
    if (priv) {
        tag = self ? QStringLiteral("<span style='color:#d97706;font-size:10px;'>[私聊 → %1]</span> ")
                         .arg(escaped(to))
                   : QStringLiteral("<span style='color:#d97706;font-size:10px;'>[私聊]</span> ");
    }

    if (self) {
        m_view->append(QStringLiteral(
            "<table width='100%' cellspacing='0' cellpadding='0'><tr><td align='right'>"
            "<span style='color:#94a3b8;font-size:10px;'>%1%2 · %3</span></td></tr>"
            "<tr><td align='right'>"
            "<span style='background-color:#0f9d76;color:#ffffff;'>　%4　</span>"
            "</td></tr></table>").arg(tag, escaped(from), escaped(time), escaped(text)));
    } else {
        m_view->append(QStringLiteral(
            "<table width='100%' cellspacing='0' cellpadding='0'><tr><td align='left'>"
            "<span style='color:#0f9d76;font-weight:600;'>%2</span>"
            "<span style='color:#94a3b8;font-size:10px;'> · %3</span>%1</td></tr>"
            "<tr><td align='left'>"
            "<span style='background-color:#eef2f7;color:#1f2937;'>　%4　</span>"
            "</td></tr></table>").arg(tag, escaped(from), escaped(time), escaped(text)));
    }
    m_view->verticalScrollBar()->setValue(m_view->verticalScrollBar()->maximum());
}

void ChatWindow::runDemo(int script)
{
    const QStringList first = {
        "大家好，我是 wliu",
        "实验四的多线程聊天室，服务器用了 4 个线程的线程池",
        "界面不卡，消息也是即时的"};
    const QStringList second = {
        "你好 wliu，我是 wliu1",
        "我这边能看到 3 个在线用户",
        "广播消息没有重复也没有丢"};
    const QStringList third = {
        "我也进来了，大家晚上好",
        "这个界面比实验要求里的清爽一些",
        "待会儿测一下我断线，你们看用户列表会不会更新"};

    QStringList lines;
    if (script == 1)
        lines = first;
    else if (script == 2)
        lines = second;
    else
        lines = third;

    for (int i = 0; i < lines.size(); ++i) {
        QTimer::singleShot(800 + i * 900, this, [this, lines, i] {
            m_input->setText(lines.at(i));
            m_sendBtn->click();
        });
    }
    if (script == 1) {
        QTimer::singleShot(3200, this, [this] {
            m_client->sendPrivate("wliu1", "这条是私聊，只有你能看到（服务器中转）");
        });
    }
}

void ChatWindow::closeEvent(QCloseEvent *event)
{
    m_client->leave();
    QWidget::closeEvent(event);
}
