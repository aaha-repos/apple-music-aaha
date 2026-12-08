#include "ProfileFactory.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QWebEngineProfile>

#include <memory>
#include <sys/stat.h>
#include <unistd.h>

namespace {

class TestHome {
public:
    explicit TestHome(const QString &path)
        : hadHome(qEnvironmentVariableIsSet("HOME")), oldHome(qgetenv("HOME"))
    {
        qputenv("HOME", QFile::encodeName(path));
    }

    ~TestHome()
    {
        if (hadHome)
            qputenv("HOME", oldHome);
        else
            qunsetenv("HOME");
    }

private:
    bool hadHome;
    QByteArray oldHome;
};

class XdgHomes {
public:
    explicit XdgHomes(const QString &root)
        : hadDataHome(qEnvironmentVariableIsSet("XDG_DATA_HOME")),
          hadCacheHome(qEnvironmentVariableIsSet("XDG_CACHE_HOME")),
          oldDataHome(qgetenv("XDG_DATA_HOME")), oldCacheHome(qgetenv("XDG_CACHE_HOME"))
    {
        dataHome = QDir(root).filePath(QStringLiteral("data"));
        cacheHome = QDir(root).filePath(QStringLiteral("cache"));
        qputenv("XDG_DATA_HOME", QFile::encodeName(dataHome));
        qputenv("XDG_CACHE_HOME", QFile::encodeName(cacheHome));
    }

    ~XdgHomes()
    {
        if (hadDataHome)
            qputenv("XDG_DATA_HOME", oldDataHome);
        else
            qunsetenv("XDG_DATA_HOME");
        if (hadCacheHome)
            qputenv("XDG_CACHE_HOME", oldCacheHome);
        else
            qunsetenv("XDG_CACHE_HOME");
    }

    QString dataHome;
    QString cacheHome;

private:
    bool hadDataHome;
    bool hadCacheHome;
    QByteArray oldDataHome;
    QByteArray oldCacheHome;
};

mode_t directoryMode(const QString &path)
{
    struct stat info {};
    if (::stat(QFile::encodeName(path).constData(), &info) != 0)
        return 0;
    return info.st_mode & 0777;
}

} // namespace

class ProfileFactoryTest : public QObject {
    Q_OBJECT

private slots:
    void resolvesIsolatedPrivatePaths();
    void createsNamedPersistentProfile();
    void rejectsUncreatablePath_data();
    void rejectsUncreatablePath();
    void rejectsUnrelatedProfilePaths();
    void rejectsRelativeXdgHomes_data();
    void rejectsRelativeXdgHomes();
    void rejectsXdgHomesInsideElectronProfile_data();
    void rejectsXdgHomesInsideElectronProfile();
    void securesOrganizationDirectories_data();
    void securesOrganizationDirectories();
};

void ProfileFactoryTest::resolvesIsolatedPrivatePaths()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    XdgHomes homes(root.path());

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY2(paths.has_value(), qPrintable(error));
    QVERIFY(error.isEmpty());
    QCOMPARE(QCoreApplication::applicationName(), QStringLiteral("apple-music-aaha-qt-dev"));
    QVERIFY(paths->storage.startsWith(homes.dataHome + QLatin1Char('/')));
    QVERIFY(paths->cache.startsWith(homes.cacheHome + QLatin1Char('/')));
    QCOMPARE(QFileInfo(paths->storage).fileName(), QStringLiteral("apple-music-aaha-qt-dev"));
    QCOMPARE(QFileInfo(paths->cache).fileName(), QStringLiteral("apple-music-aaha-qt-dev"));
    QVERIFY(!QDir::cleanPath(paths->storage).split(QLatin1Char('/')).contains(QStringLiteral("Apple Music")));
    QVERIFY(!QDir::cleanPath(paths->cache).split(QLatin1Char('/')).contains(QStringLiteral("Apple Music")));
    QVERIFY(QFileInfo(paths->storage).isDir());
    QVERIFY(QFileInfo(paths->cache).isDir());
    QCOMPARE(directoryMode(paths->storage), mode_t(0700));
    QCOMPARE(directoryMode(paths->cache), mode_t(0700));
}

void ProfileFactoryTest::createsNamedPersistentProfile()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    XdgHomes homes(root.path());

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY2(paths.has_value(), qPrintable(error));

    std::unique_ptr<QWebEngineProfile> profile(createPersistentProfile(*paths, nullptr));
    QVERIFY(profile != nullptr);
    QCOMPARE(profile->storageName(), QStringLiteral("apple-music-aaha-qt-dev"));
    QVERIFY(!profile->isOffTheRecord());
    QCOMPARE(profile->persistentStoragePath(), paths->storage);
    QCOMPARE(profile->cachePath(), paths->cache);
    QCOMPARE(profile->persistentCookiesPolicy(), QWebEngineProfile::ForcePersistentCookies);
}

void ProfileFactoryTest::rejectsUncreatablePath_data()
{
    QTest::addColumn<bool>("blockDataHome");
    QTest::newRow("data") << true;
    QTest::newRow("cache") << false;
}

void ProfileFactoryTest::rejectsUncreatablePath()
{
    QFETCH(bool, blockDataHome);
    QTemporaryDir root;
    QVERIFY(root.isValid());
    XdgHomes homes(root.path());

    const QString blockedParent = QDir(root.path()).filePath(QStringLiteral("regular-file"));
    QFile file(blockedParent);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    const QString impossibleHome = QDir(blockedParent).filePath(QStringLiteral("child"));
    qputenv(blockDataHome ? "XDG_DATA_HOME" : "XDG_CACHE_HOME", QFile::encodeName(impossibleHome));

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY(!paths.has_value());
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFileInfo(impossibleHome).exists());

    const ProfilePaths unusable {
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
    };
    QVERIFY(createPersistentProfile(unusable, nullptr) == nullptr);
}

void ProfileFactoryTest::rejectsUnrelatedProfilePaths()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    XdgHomes homes(root.path());

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY2(paths.has_value(), qPrintable(error));

    const QString unrelated = QDir(root.path()).filePath(QStringLiteral("config/Apple Music"));
    QVERIFY(QDir().mkpath(unrelated));
    QVERIFY(::chmod(QFile::encodeName(unrelated).constData(), 0755) == 0);
    const ProfilePaths wrongPaths {unrelated, paths->cache};

    std::unique_ptr<QWebEngineProfile> profile(createPersistentProfile(wrongPaths, nullptr));
    QVERIFY(profile == nullptr);
    QCOMPARE(directoryMode(unrelated), mode_t(0755));
}

void ProfileFactoryTest::rejectsRelativeXdgHomes_data()
{
    QTest::addColumn<bool>("relativeDataHome");
    QTest::newRow("data") << true;
    QTest::newRow("cache") << false;
}

void ProfileFactoryTest::rejectsRelativeXdgHomes()
{
    QFETCH(bool, relativeDataHome);
    QTemporaryDir root;
    QVERIFY(root.isValid());
    TestHome home(root.path());
    XdgHomes homes(root.path());
    QCOMPARE(QDir::homePath(), root.path());
    qputenv(relativeDataHome ? "XDG_DATA_HOME" : "XDG_CACHE_HOME", "relative-home");

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY(!paths.has_value());
    QVERIFY(!error.isEmpty());

    const ProfilePaths fallback {
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
    };
    QVERIFY(createPersistentProfile(fallback, nullptr) == nullptr);
}

void ProfileFactoryTest::rejectsXdgHomesInsideElectronProfile_data()
{
    QTest::addColumn<bool>("dataHome");
    QTest::addColumn<bool>("viaSymlink");
    QTest::newRow("data-direct") << true << false;
    QTest::newRow("cache-direct") << false << false;
    QTest::newRow("data-symlink") << true << true;
    QTest::newRow("cache-symlink") << false << true;
}

void ProfileFactoryTest::rejectsXdgHomesInsideElectronProfile()
{
    QFETCH(bool, dataHome);
    QFETCH(bool, viaSymlink);
    QTemporaryDir root;
    QVERIFY(root.isValid());
    TestHome home(root.path());
    XdgHomes homes(root.path());
    QCOMPARE(QDir::homePath(), root.path());

    const QString electronProfile = QDir(root.path()).filePath(QStringLiteral(".config/Apple Music"));
    QVERIFY(QDir().mkpath(electronProfile));
    const QString marker = QDir(electronProfile).filePath(QStringLiteral("existing-state"));
    QFile file(marker);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    QString configuredHome = electronProfile;
    if (viaSymlink) {
        configuredHome = QDir(root.path()).filePath(QStringLiteral("linked-home"));
        QVERIFY(::symlink(QFile::encodeName(electronProfile).constData(),
                          QFile::encodeName(configuredHome).constData()) == 0);
    }
    qputenv(dataHome ? "XDG_DATA_HOME" : "XDG_CACHE_HOME", QFile::encodeName(configuredHome));

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY(!paths.has_value());
    QVERIFY(!error.isEmpty());

    const ProfilePaths unsafe {
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
    };
    QVERIFY(createPersistentProfile(unsafe, nullptr) == nullptr);
    QVERIFY(QFileInfo(marker).isFile());
    QVERIFY(!QFileInfo(QDir(electronProfile).filePath(QStringLiteral("Adam And His Agents"))).exists());
}

void ProfileFactoryTest::securesOrganizationDirectories_data()
{
    QTest::addColumn<bool>("existingLooseParents");
    QTest::newRow("new") << false;
    QTest::newRow("existing-loose") << true;
}

void ProfileFactoryTest::securesOrganizationDirectories()
{
    QFETCH(bool, existingLooseParents);
    QTemporaryDir root;
    QVERIFY(root.isValid());
    XdgHomes homes(root.path());

    for (const QString &base : {homes.dataHome, homes.cacheHome}) {
        QVERIFY(QDir().mkpath(base));
        QVERIFY(::chmod(QFile::encodeName(base).constData(), 0755) == 0);
        if (existingLooseParents) {
            const QString organization = QDir(base).filePath(QStringLiteral("Adam And His Agents"));
            QVERIFY(QDir().mkpath(organization));
            QVERIFY(::chmod(QFile::encodeName(organization).constData(), 0755) == 0);
        }
    }

    QString error;
    const auto paths = resolveProfilePaths(&error);
    QVERIFY2(paths.has_value(), qPrintable(error));
    for (const QString &path : {paths->storage, paths->cache}) {
        const QString organization = QFileInfo(path).absolutePath();
        QCOMPARE(QFileInfo(organization).fileName(), QStringLiteral("Adam And His Agents"));
        QCOMPARE(directoryMode(organization), mode_t(0700));
        QCOMPARE(directoryMode(path), mode_t(0700));
    }
    QCOMPARE(directoryMode(homes.dataHome), mode_t(0755));
    QCOMPARE(directoryMode(homes.cacheHome), mode_t(0755));
}

QTEST_MAIN(ProfileFactoryTest)

#include "ProfileFactoryTest.moc"
