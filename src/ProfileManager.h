#pragma once

#include "Profile.h"
#include <QString>
#include <QList>
#include <QStringList>
#include <QJsonObject>
#include <memory>

/**
 * @class ProfileManager
 * @brief Manages all profiles - loading, saving, CRUD operations
 * 
 * Responsibilities:
 * - Load profiles from JSON file
 * - Save profiles to JSON file
 * - Create/Read/Update/Delete operations
 * - Group and filter management
 * - Find profiles by ID, name, or group
 * - Support for subscription profiles
 */
class ProfileManager : public QObject
{
    Q_OBJECT

public:
    explicit ProfileManager(const QString &configDir, QObject *parent = nullptr);
    ~ProfileManager();

    /**
     * @brief Load all profiles from disk
     * @return true if successful
     */
    bool loadProfiles();

    /**
     * @brief Save all profiles to disk
     * @return true if successful
     */
    bool saveProfiles();

    /**
     * @brief Add new profile
     */
    void addProfile(const Profile &profile);

    /**
     * @brief Get profile by ID
     */
    Profile *getProfile(const QString &id);

    /**
     * @brief Update existing profile
     */
    bool updateProfile(const QString &id, const Profile &profile);

    /**
     * @brief Delete profile by ID
     */
    bool deleteProfile(const QString &id);

    /**
     * @brief Import profile from URL
     * @param url Server URL (vmess://, vless://, etc.)
     * @param group Group to add to
     * @return Profile ID if successful, empty string if failed
     */
    QString importFromUrl(const QString &url, const QString &group = "Default");

    /**
     * @brief Import profile from base64
     */
    QString importFromBase64(const QString &base64, const QString &group = "Default");

    /**
     * @brief Import batch from raw config (one per line)
     */
    QStringList importBatch(const QStringList &configs, const QString &group = "Default");

    /**
     * @brief Get all profiles
     */
    const QList<Profile> &getAllProfiles() const { return profiles; }

    /**
     * @brief Get profiles by group
     */
    QList<Profile> getProfilesByGroup(const QString &group) const;

    /**
     * @brief Get all groups
     */
    QStringList getAllGroups() const;

    /**
     * @brief Select profile
     */
    void selectProfile(const QString &id);

    /**
     * @brief Get currently selected profile
     */
    Profile *getSelectedProfile();

    /**
     * @brief Get last error message
     */
    QString getLastError() const { return lastError; }

    /**
     * @brief Check if profile path exists
     */
    static bool profilesFileExists(const QString &configDir);

signals:
    /**
     * @brief Emitted when profiles loaded
     */
    void profilesLoaded(int count);

    /**
     * @brief Emitted when profiles saved
     */
    void profilesSaved();

    /**
     * @brief Emitted when profile added
     */
    void profileAdded(const QString &id);

    /**
     * @brief Emitted when profile updated
     */
    void profileUpdated(const QString &id);

    /**
     * @brief Emitted when profile deleted
     */
    void profileDeleted(const QString &id);

    /**
     * @brief Emitted when profile selected
     */
    void profileSelected(const QString &id);

private:
    QString getProfilesPath() const;
    Profile parseProfileUrl(const QString &url);
    QString generateId();

    QList<Profile> profiles;
    QString configDir;
    QString lastError;
    QString selectedProfileId;
};
