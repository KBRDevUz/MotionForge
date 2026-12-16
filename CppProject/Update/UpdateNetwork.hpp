#pragma once

#include "UpdateCore.hpp"
#include <QNetworkAccessManager>
#include <QObject>
#include <functional>

namespace MotionForge::Updates
{
    class Transfer;

    class GitHubClient final : public QObject
    {
    public:
        explicit GitHubClient(QObject* parent = nullptr);
        ~GitHubClient() override;
        void check(const QString& version, bool beta, const QByteArray& token,
                   std::function<void(std::optional<Release>, const QString&)> finished);
        void notes(const Release& release, const QByteArray& token,
                   std::function<void(const QString&, const QString&)> finished);
        void manifest(const Release& release, const QByteArray& token,
                      std::function<void(std::optional<Manifest>, const QString&)> finished);
        void download(const Release& release, const Manifest& manifest, const QByteArray& token,
                      const QString& filename, std::function<void(qint64, qint64)> progress,
                      std::function<void(const QString&)> finished);
        void downloadSetup(const Release& release, const QByteArray& token,
                           const QString& filename, std::function<void(qint64, qint64)> progress,
                           std::function<void(const QString&)> finished);
        void cancel();

    private:
        void checkPage(int page);
        QNetworkAccessManager manager;
        Transfer* transfer = nullptr;
        QString installedVersion;
        bool includeBeta = false;
        QByteArray accessToken;
        QVector<Release> releases;
        std::function<void(std::optional<Release>, const QString&)> checked;
    };
}
