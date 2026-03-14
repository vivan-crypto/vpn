#include "ProfileManager.h"
#include "Logger.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
#include <QUuid>
#include <QUrl>

ProfileManager::ProfileManager(const QString &configDir, QObject *parent)
    : QObject(parent), configDir(configDir)
{
    // Create config directory if needed
    QDir dir(configDir);
    if (!dir.exists()) {
        dir.mkpath(configDir);
        Logger::info("Created config directory: " + configDir);
    }
}

ProfileManager::~ProfileManager()
{
    saveProfiles();
}

bool ProfileManager::loadProfiles()
{
    QString path = getProfilesPath();
    QFile file(path);

    if (!file.exists()) {
        Logger::info("No profiles file found at: " + path);
        return true;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        lastError = "Cannot open profiles file: " + file.errorString();
        Logger::error(lastError);
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        lastError = "Invalid profiles format (expected JSON array)";
        Logger::error(lastError);
        return false;
    }

    profiles.clear();
    QJsonArray array = doc.array();

    for (int i = 0; i < array.size(); ++i) {
        QJsonObject obj = array[i].toObject();
        Profile profile = Profile::fromJson(obj);
        if (profile.isValid()) {
            profiles.append(profile);
        }
    }

    Logger::info("Loaded " + QString::number(profiles.size()) + " profiles");
    emit profilesLoaded(profiles.size());

    return true;
}

bool ProfileManager::saveProfiles()
{
    QString path = getProfilesPath();

    QJsonArray array;
    for (const auto &profile : profiles) {
        array.append(profile.toJson());
    }

    QJsonDocument doc(array);
    QFile file(path);

    if (!file.open(QIODevice::WriteOnly)) {
        lastError = "Cannot write profiles file: " + file.errorString();
        Logger::error(lastError);
        return false;
    }

    file.write(doc.toJson());
    file.close();

    Logger::info("Saved " + QString::number(profiles.size()) + " profiles");
    emit profilesSaved();

    return true;
}

void ProfileManager::addProfile(const Profile &profile)
{
    profiles.append(profile);
    Logger::info("Profile added: " + profile.getName());
    emit profileAdded(profile.getId());
    saveProfiles();
}

Profile *ProfileManager::getProfile(const QString &id)
{
    for (auto &profile : profiles) {
        if (profile.getId() == id) {
            return &profile;
        }
    }
    return nullptr;
}

bool ProfileManager::updateProfile(const QString &id, const Profile &profile)
{
    for (int i = 0; i < profiles.size(); ++i) {
        if (profiles[i].getId() == id) {
            profiles[i] = profile;
            Logger::info("Profile updated: " + profile.getName());
            emit profileUpdated(id);
            saveProfiles();
            return true;
        }
    }

    lastError = "Profile not found: " + id;
    Logger::error(lastError);
    return false;
}

bool ProfileManager::deleteProfile(const QString &id)
{
    for (int i = 0; i < profiles.size(); ++i) {
        if (profiles[i].getId() == id) {
            QString name = profiles[i].getName();
            profiles.removeAt(i);
            Logger::info("Profile deleted: " + name);
            emit profileDeleted(id);
            saveProfiles();
            return true;
        }
    }

    lastError = "Profile not found: " + id;
    Logger::error(lastError);
    return false;
}

QString ProfileManager::importFromUrl(const QString &url, const QString &group)
{
    if (url.isEmpty()) {
        lastError = "URL is empty";
        return "";
    }

    Profile profile(generateId());
    profile.setUrl(url);
    profile.setGroup(group);

    // Try to extract name from URL
    QUrl qurl(url);
    profile.setName(qurl.host().isEmpty() ? "Imported Profile" : qurl.host());

    // Detect protocol
    Profile::Protocol proto = Profile::detectProtocol(url);
    profile.setProtocol(proto);

    addProfile(profile);
    Logger::info("Imported profile: " + profile.getName());

    return profile.getId();
}

QString ProfileManager::importFromBase64(const QString &base64, const QString &group)
{
    // Decode base64
    QByteArray decoded = QByteArray::fromBase64(base64.toUtf8());
    QString decodedUrl = QString::fromUtf8(decoded);

    if (decodedUrl.isEmpty()) {
        lastError = "Failed to decode base64";
        return "";
    }

    return importFromUrl(decodedUrl, group);
}

QStringList ProfileManager::importBatch(const QStringList &configs, const QString &group)
{
    QStringList importedIds;

    for (const auto &config : configs) {
        QString trimmed = config.trimmed();
        if (!trimmed.isEmpty()) {
            QString id = importFromUrl(trimmed, group);
            if (!id.isEmpty()) {
                importedIds.append(id);
            }
        }
    }

    Logger::info("Batch imported " + QString::number(importedIds.size()) + " profiles");
    return importedIds;
}

QList<Profile> ProfileManager::getProfilesByGroup(const QString &group) const
{
    QList<Profile> result;
    for (const auto &profile : profiles) {
        if (profile.getGroup() == group) {
            result.append(profile);
        }
    }
    return result;
}

QStringList ProfileManager::getAllGroups() const
{
    QStringList groups;
    for (const auto &profile : profiles) {
        const QString &group = profile.getGroup();
        if (!group.isEmpty() && !groups.contains(group)) {
            groups.append(group);
        }
    }
    groups.sort();
    return groups;
}

void ProfileManager::selectProfile(const QString &id)
{
    // Deselect previous
    for (auto &profile : profiles) {
        if (profile.getId() == selectedProfileId) {
            profile.setSelected(false);
        }
    }

    // Select new
    for (auto &profile : profiles) {
        if (profile.getId() == id) {
            profile.setSelected(true);
            selectedProfileId = id;
            Logger::info("Profile selected: " + profile.getName());
            emit profileSelected(id);
            saveProfiles();
            return;
        }
    }

    lastError = "Profile not found: " + id;
}

Profile *ProfileManager::getSelectedProfile()
{
    return getProfile(selectedProfileId);
}

QString ProfileManager::getProfilesPath() const
{
    return configDir + "/profiles.json";
}

QString ProfileManager::generateId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

bool ProfileManager::profilesFileExists(const QString &configDir)
{
    return QFile::exists(configDir + "/profiles.json");
}
