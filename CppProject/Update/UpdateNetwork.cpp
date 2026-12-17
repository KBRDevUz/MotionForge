#include "UpdateNetwork.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QSaveFile>
#include <QTimer>
#include <memory>
#include <stdexcept>

namespace MotionForge::Updates
{
    static const QUrl PortalReleases("https://s270.surkhandc2.uz/api/updates");
    // A transfer never forwards a repository credential to a release CDN
    class Transfer final : public QObject
    {
    public:
        Transfer(QNetworkAccessManager& network, const QUrl& url, const QByteArray& token,
                 qint64 limit, qint64 exactSize, const QString& filename, bool metadata,
                 std::function<void(qint64, qint64)> progress,
                 std::function<void(const QByteArray&, const QString&)> finished, QObject* parent,
                 const QUrl& publicFallback = {})
            : QObject(parent), manager(network), accessToken(token), maximum(limit), expected(exactSize),
              apiMetadata(metadata), publicFallbackUrl(publicFallback), progress(std::move(progress)), finished(std::move(finished))
        {
            if (!filename.isEmpty())
            {
                output = std::make_unique<QSaveFile>(filename);
                output->setDirectWriteFallback(false);
            }
            timer.setSingleShot(true);
            connect(&timer, &QTimer::timeout, this, [this] { complete({}, "The GitHub request timed out. Please try again."); });
            // Bound the complete request, including redirects, as well as idle transfer time
            timer.start(output ? 30 * 60 * 1000 : 90 * 1000);
            QTimer::singleShot(0, this, [this, url]
            {
                if (accessToken.size() > 2048)
                {
                    complete({}, "The GitHub token is too long.");
                    return;
                }
                for (const auto c : accessToken)
                    if (uchar(c) < 33 || uchar(c) > 126)
                    {
                        complete({}, "The GitHub token contains unsupported characters.");
                        return;
                    }
                if (output && !output->open(QIODevice::WriteOnly))
                    complete({}, "Cannot create the temporary update download.");
                else send(url);
            });
        }

        ~Transfer() override
        {
            if (reply)
            {
                reply->disconnect(this);
                reply->abort();
            }
        }

        void cancel() { complete({}, "Update cancelled. The current installation was not changed."); }

    private:
        void send(const QUrl& url)
        {
            if (done) return;
            const bool portalMetadata = apiMetadata && url == PortalReleases && accessToken.isEmpty();
            if (!portalMetadata && (!allowedDownloadUrl(url) || (apiMetadata && (!canAuthorize(url) || url.path() != releasesUrl().path()))))
            {
                complete({}, "GitHub redirected to an unsupported update address.");
                return;
            }
            QNetworkRequest request(url);
            request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
            request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
            request.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
            request.setTransferTimeout(30000);
            request.setRawHeader("User-Agent", "MotionForge-Updater");
            request.setRawHeader("Accept", apiMetadata ? "application/vnd.github+json" : "application/octet-stream");
            request.setRawHeader("Accept-Encoding", "identity");
            request.setRawHeader("X-GitHub-Api-Version", "2022-11-28");
            if (canAuthorize(url) && !accessToken.isEmpty()) request.setRawHeader("Authorization", "Bearer " + accessToken);
            reply = manager.get(request);
            reply->setReadBufferSize(256 * 1024);
            connect(reply, &QNetworkReply::readyRead, this, [this] { consume(); });
            connect(reply, &QNetworkReply::finished, this, [this] { responseFinished(); });
        }

        void consume()
        {
            if (done || !reply) return;
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (!status) return;
            const qint64 bound = status == 200 ? maximum : 65536;
            while (reply && reply->bytesAvailable() > 0)
            {
                const QByteArray bytes = reply->read(65536);
                if (bytes.isEmpty()) break;
                if (bytes.size() > bound - received)
                {
                    complete({}, "The GitHub response exceeded its allowed size.");
                    return;
                }
                received += bytes.size();
                if (status == 200)
                {
                    if (output)
                    {
                        if (output->write(bytes) != bytes.size())
                        {
                            complete({}, "Cannot write the update download. Check free disk space.");
                            return;
                        }
                    }
                    else data.append(bytes);
                    if (progress) progress(received, expected > 0 ? expected : maximum);
                }
            }
        }

        void responseFinished()
        {
            consume();
            if (done || !reply) return;
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto networkError = reply->error();
            const QUrl requestUrl = reply->url();
            const QByteArray replyRateLimitRemaining = reply->rawHeader("X-RateLimit-Remaining");
            const auto redirected = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            const auto next = reply->url().resolved(redirected);
            reply->disconnect(this);
            reply->deleteLater();
            reply = nullptr;
            if (networkError == QNetworkReply::NoError && (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) && !redirected.isEmpty())
            {
                if (requestUrl == PortalReleases) { complete({}, "Portal release redirect rejected."); return; }
                if (++redirects > 5) { complete({}, "GitHub returned too many update redirects."); return; }
                received = 0;
                data.clear();
                send(next);
                return;
            }
            // Public GitHub releases must work even when an old, revoked or
            // insufficient token was saved on this Windows account.
            if ((status == 401 || status == 404 || (status == 403 && (!apiMetadata || replyRateLimitRemaining != "0"))) &&
                !retriedPublic && !accessToken.isEmpty() && canAuthorize(requestUrl))
            {
                retriedPublic = true;
                accessToken.clear();
                received = 0;
                data.clear();
                // GitHub's anonymous asset API can return JSON metadata instead of
                // binary bytes. Retry the validated public release download URL.
                send(!apiMetadata && !publicFallbackUrl.isEmpty() ? publicFallbackUrl : requestUrl);
                return;
            }
            if (status == 401)
            {
                complete({}, "GitHub rejected the API request (HTTP 401). Public access was also attempted where possible.");
                return;
            }
            if (status == 404)
            {
                complete({}, "GitHub returned HTTP 404 for the release API. Check the configured repository and release page.");
                return;
            }
            if (status == 403 || status == 429)
            {
                const bool rateLimited = status == 429 ||
                    replyRateLimitRemaining == "0";
                complete({}, rateLimited
                    ? "GitHub API rate limit reached. Wait for the limit to reset or optionally enter a read-only GitHub token under Advanced."
                    : "GitHub refused the release request (HTTP 403). Check GitHub availability, network filtering and token permissions.");
                return;
            }
            if (status != 200 || networkError != QNetworkReply::NoError)
            {
                complete({}, "Could not download a complete response from GitHub. Check your connection and try again.");
                return;
            }
            if (expected > 0 && received != expected)
            {
                complete({}, "The downloaded asset size does not match the GitHub release.");
                return;
            }
            if (output && !output->commit())
            {
                complete({}, "Cannot finish saving the update download.");
                return;
            }
            complete(data, {});
        }

        void complete(const QByteArray& bytes, const QString& error)
        {
            if (done) return;
            done = true;
            timer.stop();
            if (reply)
            {
                reply->disconnect(this);
                reply->abort();
                reply->deleteLater();
                reply = nullptr;
            }
            if (output && !error.isEmpty()) output->cancelWriting();
            output.reset();
            const auto callback = std::move(finished);
            deleteLater();
            if (callback) callback(bytes, error);
        }

        QNetworkAccessManager& manager;
        QPointer<QNetworkReply> reply;
        QTimer timer;
        QByteArray accessToken;
        QByteArray data;
        std::unique_ptr<QSaveFile> output;
        qint64 maximum = 0;
        qint64 expected = 0;
        qint64 received = 0;
        int redirects = 0;
        bool apiMetadata = false;
        bool done = false;
        bool retriedPublic = false;
        QUrl publicFallbackUrl;
        std::function<void(qint64, qint64)> progress;
        std::function<void(const QByteArray&, const QString&)> finished;
    };

    GitHubClient::GitHubClient(QObject* parent) : QObject(parent), manager(this) {}
    GitHubClient::~GitHubClient()
    {
        // Disconnect an active reply before member callbacks and the manager are destroyed
        delete transfer;
        transfer = nullptr;
    }

    void GitHubClient::check(const QString& version, bool beta, const QByteArray& token,
                            std::function<void(std::optional<Release>, const QString&)> finished)
    {
        cancel();
        installedVersion = version;
        includeBeta = beta;
        accessToken = token;
        releases.clear();
        checked = std::move(finished);
        checkPage(accessToken.isEmpty() ? 0 : 1);
    }

    void GitHubClient::checkPage(int page)
    {
        transfer = new Transfer(manager, page == 0 ? PortalReleases : releasesUrl(page), accessToken, 4 * 1024 * 1024, -1, {}, true, {},
            [this, page](const QByteArray& bytes, const QString& error)
            {
                transfer = nullptr;
                if (!error.isEmpty()) {
                    if (page == 0 && !error.startsWith("Update cancelled")) { checkPage(1); return; }
                    auto callback = std::move(checked); if (callback) callback({}, error); return;
                }
                try
                {
                    releases += parseReleases(bytes);
                    if (page == 0 && !newestRelease(releases, installedVersion, includeBeta)) { releases.clear(); checkPage(1); return; }
                    if (page != 0 && QJsonDocument::fromJson(bytes).array().size() == 100)
                    {
                        if (page >= 10) throw std::runtime_error("More than 1,000 releases were returned. Please check the GitHub release page manually.");
                        checkPage(page + 1);
                        return;
                    }
                    const auto release = newestRelease(releases, installedVersion, includeBeta);
                    auto callback = std::move(checked);
                    if (callback) callback(release, {});
                }
                catch (const std::exception& exception)
                {
                    if (page == 0) { releases.clear(); checkPage(1); return; }
                    auto callback = std::move(checked);
                    if (callback) callback({}, QString::fromUtf8(exception.what()));
                }
            }, this);
    }

    void GitHubClient::notes(const Release& release, const QByteArray& token,
                             std::function<void(const QString&, const QString&)> finished)
    {
        cancel();
        transfer = new Transfer(manager, releaseNotesUrl(release), token, 512 * 1024, -1, {}, true, {},
            [this, release, finished](const QByteArray& bytes, const QString& error)
            {
                transfer=nullptr;
                if (!error.isEmpty()) { finished(release.notes, error); return; }
                const auto object=QJsonDocument::fromJson(bytes).object();
                const auto raw=QByteArray::fromBase64(object.value("content").toString().toLatin1());
                if (object.value("encoding").toString()!="base64" ||
                    object.value("path").toString()!="docs/releases/"+release.version+".md" ||
                    raw.size()>128*1024 || raw.isEmpty() || raw.size()!=object.value("size").toInt(-1))
                {
                    finished(release.notes, "The tagged Markdown file is missing or invalid.");
                    return;
                }
                finished(QString::fromUtf8(raw), {});
            }, this);
    }

    void GitHubClient::manifest(const Release& release, const QByteArray& token,
                               std::function<void(std::optional<Manifest>, const QString&)> finished)
    {
        transfer = new Transfer(manager, (token.isEmpty() ? publicAssetUrl(release, release.manifest) : assetUrl(release.manifest.id)), token, MaxManifestBytes,
            release.manifest.size, {}, false, {},
            [this, release, finished](const QByteArray& bytes, const QString& error)
            {
                transfer = nullptr;
                if (!error.isEmpty()) { finished({}, error); return; }
                try { finished(parseManifest(bytes, release), {}); }
                catch (const std::exception& exception) { finished({}, QString::fromUtf8(exception.what())); }
            }, this, publicAssetUrl(release, release.manifest));
    }

    void GitHubClient::download(const Release& release, const Manifest& manifest, const QByteArray& token,
                               const QString& filename, std::function<void(qint64, qint64)> progress,
                               std::function<void(const QString&)> finished)
    {
        transfer = new Transfer(manager, (token.isEmpty() ? publicAssetUrl(release, release.package) : assetUrl(release.package.id)), token, manifest.size,
            manifest.size, filename, false, std::move(progress),
            [this, finished](const QByteArray&, const QString& error) { transfer = nullptr; finished(error); }, this, publicAssetUrl(release, release.package));
    }

    void GitHubClient::downloadSetup(const Release& release, const QByteArray& token,
                                     const QString& filename, std::function<void(qint64, qint64)> progress,
                                     std::function<void(const QString&)> finished)
    {
        if (release.setup.id <= 0 || release.setup.size <= 0 || release.setup.digest.size() != 64)
        {
            finished("This release has no independently checksummed Windows Setup. Use its release page instead.");
            return;
        }
        transfer = new Transfer(manager, (token.isEmpty() ? publicAssetUrl(release, release.setup) : assetUrl(release.setup.id)),
            token, release.setup.size, release.setup.size, filename, false, std::move(progress),
            [this, release, filename, finished](const QByteArray&, const QString& error)
            {
                transfer = nullptr;
                if (!error.isEmpty()) { finished(error); return; }
                try
                {
                    if (sha256File(filename) != release.setup.digest) { finished("Setup SHA-256 mismatch. Nothing was run."); return; }
                    finished({});
                }
                catch (const std::exception& exception) { finished(QString::fromUtf8(exception.what())); }
            }, this, publicAssetUrl(release, release.setup));
    }

    void GitHubClient::cancel()
    {
        if (transfer) transfer->cancel();
        transfer = nullptr;
    }
}
