#include "ServerWindow.h"

#include "ServerCore.h"

#include <QDateTime>
#include <QFile>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
const QString kTitle = QStringLiteral("吕泽凯的聊天室　2024414290228");
}

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    m_core = new ServerCore(this);

    connect(m_core, &ServerCore::logLine, this, &ServerWindow::appendLog);
    connect(m_core, &ServerCore::usersChanged, this, [this](const QStringList &users) {
        m_users->setRowCount(users.size());
        for (int i = 0; i < users.size(); ++i) {
            auto *item = new QTableWidgetItem(users[i]);
            item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            m_users->setItem(i, 0, item);
        }
    });
    connect(m_core, &ServerCore::statsChanged, this, [this](int users, int sessions) {
        m_counts->setText(QStringLiteral("在线用户 %1　·　连接 %2　·　线程池 4")
                              .arg(users).arg(sessions));
    });
    connect(m_core, &ServerCore::stateChanged, this, [this](bool running) {
        m_toggle->setText(running ? "停止服务器" : "启动服务器");
        m_toggle->setProperty("state", running ? "stop" : "start");
        m_toggle->style()->unpolish(m_toggle);
        m_toggle->style()->polish(m_toggle);
        m_portBox->setEnabled(!running);
        m_stateLabel->setText(running ? QStringLiteral("运行中 · 端口 %1").arg(m_core->port())
                                      : "未启动");
        m_dot->setStyleSheet(running ? "color:#12b886;font-size:20px;" : "color:#adb5bd;font-size:20px;");
    });
}

ServerWindow::~ServerWindow()
{
    // 先停服务并断开信号：否则 m_core 作为子对象会在界面控件销毁之后才析构，
    // 其 stop() 发出的信号会落到已经销毁的按钮上，导致退出时崩溃。
    if (m_core) {
        m_core->stop();
        m_core->disconnect(this);
    }
}

void ServerWindow::buildUi()
{
    setWindowTitle(QStringLiteral("聊天室服务器"));
    resize(940, 620);
    setStyleSheet(R"(
        QWidget { font-family:"Microsoft YaHei UI","Microsoft YaHei"; font-size:13px; color:#1f2937; }
        #banner { background:#0f9d76; }
        #bannerTitle { color:#ffffff; font-size:22px; font-weight:700; }
        #bannerSub { color:#d3f2e8; font-size:12px; }
        #panel { background:#f6f8fb; }
        QPlainTextEdit { background:#ffffff; border:1px solid #dfe5ee; border-radius:10px;
                         font-family:Consolas,"Courier New"; font-size:12px; padding:8px; }
        QTableWidget { background:#ffffff; border:1px solid #dfe5ee; border-radius:10px; }
        QHeaderView::section { background:#eef2f8; color:#5b6b82; border:none;
                               border-bottom:1px solid #dfe5ee; padding:7px; font-weight:600; }
        QSpinBox { border:1px solid #dfe5ee; border-radius:8px; padding:5px 8px; background:#fff; }
        #toggle { border:none; border-radius:8px; padding:8px 20px; color:#fff;
                  background:#0f9d76; font-weight:600; }
        #toggle[state="stop"] { background:#e03131; }
        #hint { color:#8494ab; font-size:12px; }
    )");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *banner = new QWidget;
    banner->setObjectName("banner");
    banner->setFixedHeight(88);
    auto *bl = new QVBoxLayout(banner);
    bl->setContentsMargins(28, 14, 28, 14);
    bl->setSpacing(2);
    auto *title = new QLabel(kTitle);
    title->setObjectName("bannerTitle");
    auto *sub = new QLabel(QStringLiteral("服务器端 · 多线程 + 线程池 · JSON 协议"));
    sub->setObjectName("bannerSub");
    bl->addWidget(title);
    bl->addWidget(sub);
    root->addWidget(banner);

    auto *panel = new QWidget;
    panel->setObjectName("panel");
    auto *pl = new QVBoxLayout(panel);
    pl->setContentsMargins(22, 16, 22, 16);
    pl->setSpacing(12);

    auto *row = new QHBoxLayout;
    auto *portLabel = new QLabel("监听端口");
    m_portBox = new QSpinBox;
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8899);
    m_portBox->setFixedWidth(110);
    m_toggle = new QPushButton("启动服务器");
    m_toggle->setObjectName("toggle");
    m_toggle->setProperty("state", "start");
    m_toggle->setCursor(Qt::PointingHandCursor);
    m_dot = new QLabel("●");
    m_stateLabel = new QLabel("未启动");
    m_counts = new QLabel;
    m_counts->setObjectName("hint");

    row->addWidget(portLabel);
    row->addWidget(m_portBox);
    row->addWidget(m_toggle);
    row->addSpacing(16);
    row->addWidget(m_dot);
    row->addWidget(m_stateLabel);
    row->addStretch();
    row->addWidget(m_counts);
    pl->addLayout(row);

    auto *body = new QHBoxLayout;
    body->setSpacing(14);

    auto *left = new QVBoxLayout;
    left->setSpacing(6);
    auto *logTitle = new QLabel("服务器日志");
    logTitle->setStyleSheet("font-weight:600;color:#374151;");
    m_log = new QPlainTextEdit;
    m_log->setReadOnly(true);
    left->addWidget(logTitle);
    left->addWidget(m_log, 1);
    body->addLayout(left, 3);

    auto *right = new QVBoxLayout;
    right->setSpacing(6);
    auto *userTitle = new QLabel("在线用户");
    userTitle->setStyleSheet("font-weight:600;color:#374151;");
    m_users = new QTableWidget;
    m_users->setColumnCount(1);
    m_users->setHorizontalHeaderLabels({"昵称"});
    m_users->horizontalHeader()->setStretchLastSection(true);
    m_users->verticalHeader()->setVisible(false);
    m_users->verticalHeader()->setDefaultSectionSize(30);
    m_users->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_users->setSelectionMode(QAbstractItemView::NoSelection);
    m_users->setShowGrid(false);
    right->addWidget(userTitle);
    right->addWidget(m_users, 1);
    body->addLayout(right, 1);

    pl->addLayout(body, 1);

    auto *foot = new QLabel(QStringLiteral("提示：关闭窗口前请先停止服务器；"
                                           "客户端异常断开时，用户列表会自动同步。"));
    foot->setObjectName("hint");
    pl->addWidget(foot);

    root->addWidget(panel, 1);

    connect(m_toggle, &QPushButton::clicked, this, [this] {
        if (m_core->running())
            m_core->stop();
        else
            m_core->start(static_cast<quint16>(m_portBox->value()));
    });
}

void ServerWindow::autoStart(quint16 port)
{
    m_portBox->setValue(port);
    m_core->start(port);
}

void ServerWindow::appendLog(const QString &time, const QString &text)
{
    m_log->appendPlainText(QStringLiteral("[%1] %2").arg(time, text));
}
