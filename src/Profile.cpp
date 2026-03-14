#include "Profile.h"
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QUrl>
#include <QRandomGenerator>

Profile::Profile(const QString &id)
    : id(id.isEmpty() ? QString::number(QRandomGenerator::global()->generate()) : id),
      protocol(Unknown),
      color(128, 128, 128) // Gray default
{
}

Profile Profile::fromJson(const QJsonObject &json)
{
    Profile profile;

    profile.id = json["id"].toString();
    profile.name = json["name"].toString("Unnamed Profile");
    profile.group = json["group"].toString("Default");
    profile.url = json["url"].toString();
    profile.rawConfig = json["config"].toString();
    profile.delay = json["delay"].toInt(-1);
    profile.selected = json["selected"].toBool(false);

    // Parse protocol
    QString protocolStr = json["protocol"].toString();
    if (protocolStr == "vless") profile.protocol = VLESS;
    else if (protocolStr == "vmess") profile.protocol = VMess;
    else if (protocolStr == "hysteria2") profile.protocol = Hysteria2;
    else if (protocolStr == "shadowsocks") profile.protocol = Shadowsocks;
    else if (protocolStr == "trojan") profile.protocol = Trojan;
    else if (protocolStr == "socks5") profile.protocol = SOCKS5;
    else if (protocolStr == "http") profile.protocol = HTTP;
    else profile.protocol = detectProtocol(profile.url);

    // Parse tags
    QJsonArray tagsArray = json["tags"].toArray();
    for (const auto &tag : tagsArray) {
        profile.tags.append(tag.toString());
    }

    // Parse color
    QString colorStr = json["color"].toString("#808080");
    profile.color = QColor(colorStr);

    // Parse last test time
    QString timeStr = json["lastTestTime"].toString();
    if (!timeStr.isEmpty()) {
        profile.lastTestTime = QDateTime::fromString(timeStr, Qt::ISODate);
    }

    return profile;
}

QJsonObject Profile::toJson() const
{
    QJsonObject json;

    json["id"] = id;
    json["name"] = name;
    json["group"] = group;
    json["url"] = url;
    json["config"] = rawConfig;
    json["delay"] = delay;
    json["selected"] = selected;
    json["protocol"] = protocolName(protocol).toLower();

    QJsonArray tagsArray;
    for (const auto &tag : tags) {
        tagsArray.append(tag);
    }
    json["tags"] = tagsArray;

    json["color"] = color.name();
    
    if (lastTestTime.isValid()) {
        json["lastTestTime"] = lastTestTime.toString(Qt::ISODate);
    }

    return json;
}

void Profile::addTag(const QString &tag)
{
    if (!tag.isEmpty() && !tags.contains(tag)) {
        tags.append(tag);
    }
}

void Profile::removeTag(const QString &tag)
{
    tags.removeAll(tag);
}

Profile::Protocol Profile::detectProtocol(const QString &url)
{
    if (url.startsWith("vless://")) return VLESS;
    if (url.startsWith("vmess://")) return VMess;
    if (url.startsWith("hysteria2://")) return Hysteria2;
    if (url.startsWith("shadowsocks://") || url.startsWith("ss://")) return Shadowsocks;
    if (url.startsWith("trojan://")) return Trojan;
    if (url.startsWith("socks5://")) return SOCKS5;
    if (url.startsWith("http://") || url.startsWith("https://")) return HTTP;
    return Unknown;
}

QString Profile::protocolName(Protocol p)
{
    switch (p) {
    case VLESS: return "VLESS";
    case VMess: return "VMess";
    case Hysteria2: return "Hysteria2";
    case Shadowsocks: return "Shadowsocks";
    case Trojan: return "Trojan";
    case SOCKS5: return "SOCKS5";
    case HTTP: return "HTTP";
    case Unknown: return "Unknown";
    }
    return "Unknown";
}

bool Profile::isValid() const
{
    return !id.isEmpty() && !name.isEmpty() && 
           (!url.isEmpty() || !rawConfig.isEmpty()) &&
           protocol != Unknown;
}

QString Profile::displayName() const
{
    if (delay > 0) {
        return QString("%1 (%2ms)").arg(name).arg(delay);
    }
    return name;
}

bool Profile::isSubscription() const
{
    return url.startsWith("http://") || url.startsWith("https://");
}
