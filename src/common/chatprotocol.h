#pragma once

// 客户端与服务器共用的消息格式：一行一个 JSON 对象，以 \n 分帧。
// 统一在这里封装，保证两端解析逻辑一致。

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace chat {

inline constexpr quint16 kPort = 8899;
inline constexpr int kHeartbeatMs = 15000;

enum MsgType { Login, Logout, Message, Private, Ping };

inline QByteArray encode(const QJsonObject &obj)
{
    QByteArray line = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    line.append('\n');
    return line;
}

inline bool decode(const QByteArray &line, QJsonObject *out)
{
    QJsonParseError err{};
    const auto doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    *out = doc.object();
    return true;
}

inline QString nowText()
{
    return QDateTime::currentDateTime().toString("HH:mm:ss");
}

} // namespace chat
