#include "ProfileFactory.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QWebEngineProfile>

#include <cerrno>
#include <sys/stat.h>

namespace {

ProfilePaths qtProfilePaths()
{
    QCoreApplication::setOrganizationName(QStringLiteral("Adam And His Agents"));
    QCoreApplication::setApplicationName(QStringLiteral("apple-music-aaha-qt-dev"));
    return {
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
    };
}

bool preparePrivateDirectory(const QString &path, QString *error)
{
    if (path.isEmpty() || !QDir::isAbsolutePath(path)) {
        if (error)
            *error = QStringLiteral("Invalid profile directory: %1").arg(path);
        return false;
    }

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        if (error)
            *error = QStringLiteral("Cannot create profile parent directory: %1").arg(path);
        return false;
    }

    const QByteArray encodedPath = QFile::encodeName(path);
    if (::mkdir(encodedPath.constData(), 0700) != 0 && errno != EEXIST) {
        if (error)
            *error = QStringLiteral("Cannot create profile directory: %1").arg(path);
        return false;
    }

    struct stat info {};
    if (::lstat(encodedPath.constData(), &info) != 0 || !S_ISDIR(info.st_mode)
        || ::chmod(encodedPath.constData(), 0700) != 0) {
        if (error)
            *error = QStringLiteral("Cannot secure profile directory: %1").arg(path);
        return false;
    }
    return true;
}

} // namespace

std::optional<ProfilePaths> resolveProfilePaths(QString *error)
{
    if (error)
        error->clear();

    const ProfilePaths paths = qtProfilePaths();
    if (!preparePrivateDirectory(paths.storage, error)
        || !preparePrivateDirectory(paths.cache, error))
        return std::nullopt;
    return paths;
}

QWebEngineProfile *createPersistentProfile(const ProfilePaths &paths, QObject *parent)
{
    const ProfilePaths expected = qtProfilePaths();
    if (paths.storage != expected.storage || paths.cache != expected.cache)
        return nullptr;

    if (!preparePrivateDirectory(paths.storage, nullptr)
        || !preparePrivateDirectory(paths.cache, nullptr))
        return nullptr;

    auto *profile = new QWebEngineProfile(QStringLiteral("apple-music-aaha-qt-dev"), parent);
    profile->setPersistentStoragePath(paths.storage);
    profile->setCachePath(paths.cache);
    profile->setPersistentCookiesPolicy(QWebEngineProfile::ForcePersistentCookies);
    return profile;
}
