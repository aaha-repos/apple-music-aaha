#include "ProfileFactory.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QWebEngineProfile>

#include <cerrno>
#include <filesystem>
#include <sys/stat.h>

namespace {

bool validConfiguredXdgHome(const char *name, QString *error)
{
    const QByteArray value = qgetenv(name);
    if (value.isEmpty() || QDir::isAbsolutePath(QFile::decodeName(value)))
        return true;
    if (error)
        *error = QStringLiteral("Relative XDG profile home is not allowed: %1")
                     .arg(QString::fromLatin1(name));
    return false;
}

bool validConfiguredXdgHomes(QString *error)
{
    return validConfiguredXdgHome("XDG_DATA_HOME", error)
        && validConfiguredXdgHome("XDG_CACHE_HOME", error);
}

bool isWithin(const std::filesystem::path &path, const std::filesystem::path &parent)
{
    auto part = path.begin();
    for (const auto &parentPart : parent) {
        if (part == path.end() || *part != parentPart)
            return false;
        ++part;
    }
    return true;
}

bool outsideElectronProfile(const ProfilePaths &paths, QString *error)
{
    const QString electronProfile = QDir(QDir::homePath()).filePath(QStringLiteral(".config/Apple Music"));
    std::error_code pathError;
    const auto electronRoot = std::filesystem::weakly_canonical(
        std::filesystem::path(QFile::encodeName(electronProfile).constData()), pathError);
    if (pathError) {
        if (error)
            *error = QStringLiteral("Cannot resolve Electron profile boundary");
        return false;
    }

    for (const QString &path : {paths.storage, paths.cache}) {
        const auto resolved = std::filesystem::weakly_canonical(
            std::filesystem::path(QFile::encodeName(path).constData()), pathError);
        if (pathError || isWithin(resolved, electronRoot)) {
            if (error)
                *error = QStringLiteral("Qt profile path overlaps Electron profile");
            return false;
        }
    }
    return true;
}

ProfilePaths qtProfilePaths()
{
    QCoreApplication::setOrganizationName(QStringLiteral("Adam And His Agents"));
    QCoreApplication::setApplicationName(QStringLiteral("apple-music-aaha-qt-dev"));
    return {
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
    };
}

bool securePrivateDirectory(const QString &path, QString *error)
{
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

bool preparePrivateDirectory(const QString &path, QString *error)
{
    if (path.isEmpty() || !QDir::isAbsolutePath(path)) {
        if (error)
            *error = QStringLiteral("Invalid profile directory: %1").arg(path);
        return false;
    }

    const QString organization = QFileInfo(path).absolutePath();
    if (QFileInfo(organization).fileName() != QStringLiteral("Adam And His Agents")) {
        if (error)
            *error = QStringLiteral("Unexpected profile organization directory: %1").arg(path);
        return false;
    }
    if (!QDir().mkpath(QFileInfo(organization).absolutePath())) {
        if (error)
            *error = QStringLiteral("Cannot create shared XDG directory: %1").arg(path);
        return false;
    }

    return securePrivateDirectory(organization, error)
        && securePrivateDirectory(path, error);
}

} // namespace

std::optional<ProfilePaths> resolveProfilePaths(QString *error)
{
    if (error)
        error->clear();

    if (!validConfiguredXdgHomes(error))
        return std::nullopt;

    const ProfilePaths paths = qtProfilePaths();
    if (!outsideElectronProfile(paths, error))
        return std::nullopt;
    if (!preparePrivateDirectory(paths.storage, error)
        || !preparePrivateDirectory(paths.cache, error))
        return std::nullopt;
    return paths;
}

QWebEngineProfile *createPersistentProfile(const ProfilePaths &paths, QObject *parent)
{
    if (!validConfiguredXdgHomes(nullptr))
        return nullptr;

    const ProfilePaths expected = qtProfilePaths();
    if (paths.storage != expected.storage || paths.cache != expected.cache)
        return nullptr;
    if (!outsideElectronProfile(paths, nullptr))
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
