# 实验四 · 多线程聊天室（Qt 服务端 + 客户端）

学号 2024414290228　姓名 吕泽凯

一个基于 QTcpServer / QTcpSocket 的多用户聊天室：服务器用 **4 个工作线程的线程池** 处理连接，
消息以 **行分隔 JSON** 传输，支持广播、私聊、用户列表同步、心跳与断线处理。

## 目录结构

```
src/
  chat.pro                  subdirs 工程
  common/chatprotocol.h     两端共用的 JSON 编解码
  server/
    main.cpp                启动参数：--port / --manual / --shot / --shot-delay
    ServerCore.*            监听、用户表、广播与私聊转发、日志
    SessionPool.*           线程池：4 个 QThread，连接轮转分配
    ClientSession.*         单连接会话（在工作线程里收发）
    ServerWindow.*          服务器界面：端口、启停、日志、在线用户
  client/
    main.cpp                --name / --server / --autologin / --script / --shot
    ChatClient.*            连接、登录、心跳、消息解析
    ChatWindow.*            登录页 + 聊天页（气泡、用户列表、私聊）
```

## 构建

```bash
# 需要 Qt 6（本工程在 Qt 6.10.3 + MinGW 13.1 下验证）
mkdir build && cd build
qmake ../src/chat.pro CONFIG+=release
mingw32-make -j8
```

产物：`server/release/ChatServer.exe`、`client/release/ChatClient.exe`。
部署时在两个 exe 所在目录执行 `windeployqt ChatServer.exe` 与 `windeployqt ChatClient.exe`。

## 运行

1. 双击 `ChatServer.exe`，默认监听 8899（界面可改端口、可停止）。
2. 双击 `ChatClient.exe`，填服务器地址 127.0.0.1、端口 8899、昵称，点「登录聊天室」。
3. 多开几个客户端即可看到用户列表同步；点右侧某个昵称进入私聊，点「取消私聊」回到广播。

## 线程模型

```
主线程（GUI）
  ├─ QTcpServer accept → 为每个连接创建 ClientSession，socket.moveToThread(worker)
  ├─ 用户表、广播、私聊路由、日志（全部在主线程，避免共享状态加锁）
  └─ 信号槽：SessionPool::message/closed → ServerCore
工作线程池（4 个 QThread）
  └─ ClientSession：readyRead、JSON 解析、写回；QSemaphore 限制待发队列 ≤ 64
```

跨线程只通过 **排队信号** 与 `QMetaObject::invokeMethod(..., Qt::QueuedConnection)` 传递数据，
GUI 控件只在主线程访问，因此界面在 3 个以上客户端高频消息时仍可拖动、不卡顿。

## 消息格式（每行一个 JSON）

| 方向 | 示例 | 说明 |
| --- | --- | --- |
| C→S | `{"kind":"login","username":"wliu"}` | 登录（重名会被拒绝） |
| C→S | `{"kind":"message","text":"大家好"}` | 广播 |
| C→S | `{"kind":"private","to":"wliu1","text":"..."}` | 私聊，服务器中转 |
| C→S | `{"kind":"ping"}` / `{"kind":"logout"}` | 心跳 / 退出 |
| S→C | `{"kind":"welcome","username":"wliu","users":[...]}` | 登录成功 + 当前用户列表 |
| S→C | `{"kind":"userlist","users":[...]}` | 用户增删后广播 |
| S→C | `{"kind":"message","from":"wliu","text":"...","time":"21:23:07"}` | 广播消息 |
| S→C | `{"kind":"private","from":"wliu","to":"wliu1","text":"..."}` | 私聊（双方都收到） |
| S→C | `{"kind":"system","text":"..."}` / `{"kind":"error","text":"..."}` | 系统提示 / 错误 |

## 演示与截图

```bash
# 服务器截图（等待 10.5 秒，期间客户端发消息）
ChatServer.exe --port 8899 --shot C:/tmp/server.png --shot-delay 10500

# 客户端自动登录并发送脚本消息（1/2/3 三套台词），到点截图后退出
ChatClient.exe --name wliu --server 127.0.0.1:8899 --autologin --script 1 \
               --shot C:/tmp/chat.png --shot-delay 12000
```

## 异常处理要点

- 昵称重复：服务器返回 `error`，客户端停在登录页并提示；
- 客户端异常断开：socket 断开触发会话析构，服务器同步用户列表并广播 `userleft`；
- 服务器关闭：先广播 `system`，再断开所有连接，客户端回到登录页并给出提示；
- 超大报文：单行超过 1MB 或消息超过 500 字会被拒绝/截断，避免刷屏拖垮服务；
- 发送积压：每个会话用 `QSemaphore(64)` 限制待发消息，慢客户端不会拖垮广播。
