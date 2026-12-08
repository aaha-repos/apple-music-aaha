#pragma once

#include <QString>

#include <optional>

class QObject;
class QWebEngineProfile;

struct ProfilePaths {
    QString storage;
    QString cache;
};

std::optional<ProfilePaths> resolveProfilePaths(QString *error);
QWebEngineProfile *createPersistentProfile(const ProfilePaths &paths, QObject *parent);
