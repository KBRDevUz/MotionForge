#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVector>
#include <functional>
#include <optional>

namespace MotionForge::Updates
{
    inline constexpr const char* Repository = "KBRDevUz/MotionForge";
    inline constexpr qint64 MaxPackageBytes = 2ll * 1024 * 1024 * 1024;
    inline constexpr qint64 MaxManifestBytes = 128 * 1024;

    struct Version
    {
        QString text;
        QStringList numbers;
        QStringList prerelease;
        bool valid = false;
    };

    struct Asset
    {
        QString name;
        qint64 id = 0;
        qint64 size = 0;
        QByteArray digest;
    };

    struct Release
    {
        QString version;
        QString tag;
        bool beta = false;
        Asset package;
        Asset manifest;
        Asset setup;
        QString notes;
    };

    struct Manifest
    {
        QString version;
        QString tag;
        QString asset;
        QString sourceCommit;
        QString archiveRoot;
        QByteArray sha256;
        qint64 size = 0;
    };

    struct InstallRequest
    {
        QString archivePath;
        QString currentDirectory;
        QString destinationParent;
        Manifest manifest;
        std::function<bool()> cancelled;
        std::function<void(const QString&, int)> progress;
    };

    struct InstallResult
    {
        QString directory;
        QString recoveryReport;
        quint64 copiedFiles = 0;
        QStringList preservedConflicts;
        QStringList warnings;
    };

    Version parseVersion(QString text);
    int compareVersions(const Version& first, const Version& second);
    QVector<Release> parseReleases(const QByteArray& json);
    std::optional<Release> newestRelease(const QVector<Release>& releases,
                                         const QString& installedVersion, bool includeBeta);
    Manifest parseManifest(const QByteArray& json, const Release& release);
    QUrl releasesUrl(int page = 1);
    QUrl releaseNotesUrl(const Release& release);
    QUrl assetUrl(qint64 id);
    QUrl publicAssetUrl(const Release& release, const Asset& asset);
    QUrl releasePage(const Release& release);
    bool canAuthorize(const QUrl& url);
    bool allowedDownloadUrl(const QUrl& url);
    QByteArray sha256File(const QString& filename, const std::function<bool()>& cancelled = {});
    InstallResult installSideBySide(const InstallRequest& request);
}
