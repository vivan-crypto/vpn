#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QColor>

/**
 * @class Profile
 * @brief Represents a single proxy/VPN profile
 * 
 * Stores complete profile information including:
 * - Server connection details (URL, protocol)
 * - Metadata (name, group, tags, delay)
 * - Appearance (color, icon)
 * - Testing info (last latency, test time)
 */
class Profile
{
public:
    enum Protocol
    {
        Unknown,
        VLESS,
        VMess,
        Hysteria2,
        Shadowsocks,
        Trojan,
        SOCKS5,
        HTTP
    };

    /**
     * @brief Create empty profile
     */
    explicit Profile(const QString &id = "");

    /**
     * @brief Create from JSON
     */
    static Profile fromJson(const QJsonObject &json);

    /**
     * @brief Convert to JSON
     */
    QJsonObject toJson() const;

    // Getters
    QString getId() const { return id; }
    QString getName() const { return name; }
    QString getGroup() const { return group; }
    QString getUrl() const { return url; }
    QString getRawConfig() const { return rawConfig; }
    Protocol getProtocol() const { return protocol; }
    QStringList getTags() const { return tags; }
    QColor getColor() const { return color; }
    int getDelay() const { return delay; }
    QDateTime getLastTestTime() const { return lastTestTime; }
    bool isSelected() const { return selected; }

    // Setters
    void setName(const QString &n) { name = n; }
    void setGroup(const QString &g) { group = g; }
    void setUrl(const QString &u) { url = u; }
    void setRawConfig(const QString &config) { rawConfig = config; }
    void setProtocol(Protocol p) { protocol = p; }
    void addTag(const QString &tag);
    void removeTag(const QString &tag);
    void setColor(const QColor &c) { color = c; }
    void setDelay(int ms) { delay = ms; lastTestTime = QDateTime::currentDateTime(); }
    void setSelected(bool s) { selected = s; }

    /**
     * @brief Parse protocol from URL or config
     */
    static Protocol detectProtocol(const QString &url);

    /**
     * @brief Get protocol name
     */
    static QString protocolName(Protocol p);

    /**
     * @brief Check if profile is valid
     */
    bool isValid() const;

    /**
     * @brief Get display name with delay
     */
    QString displayName() const;

    /**
     * @brief Check if profile URL is subscription
     */
    bool isSubscription() const;

private:
    QString id;                    // UUID or hash
    QString name;                  // Display name
    QString group;                 // Group name
    QString url;                   // Server URL or config path
    QString rawConfig;             // Full sing-box config JSON (if imported)
    Protocol protocol;             // Detected protocol
    QStringList tags;              // Custom tags
    QColor color;                  // UI color label (default gray)
    int delay = -1;                // Latency in ms (-1 = not tested)
    QDateTime lastTestTime;        // When last tested
    bool selected = false;         // Currently selected
};
