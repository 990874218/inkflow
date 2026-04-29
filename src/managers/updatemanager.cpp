#include "updatemanager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>

namespace {
QString defaultManifestUrl() {
    return QStringLiteral("https://raw.githubusercontent.com/990874218/inkflow/main/updates/update.json");
}

QString localManifestUrl() {
    const QString local = QCoreApplication::applicationDirPath() + QStringLiteral("/updates/update.json");
    return QUrl::fromLocalFile(local).toString();
}
} // namespace

UpdateManager::UpdateManager(QObject *parent) : QObject(parent), m_net(new QNetworkAccessManager(this)) {
    m_manifestUrl = defaultManifestUrl();
}

void UpdateManager::setManifestUrl(const QString &urlOrPath) {
    if (urlOrPath.isEmpty()) {
        return;
    }
    if (urlOrPath.startsWith(QStringLiteral("http://")) || urlOrPath.startsWith(QStringLiteral("https://")) ||
        urlOrPath.startsWith(QStringLiteral("file://"))) {
        m_manifestUrl = urlOrPath;
        return;
    }
    m_manifestUrl = QUrl::fromLocalFile(urlOrPath).toString();
}

void UpdateManager::checkForUpdates(bool silentIfLatest) {
    const QUrl manifestUrl(m_manifestUrl);
    if (!manifestUrl.isValid()) {
        emit updateError(tr("更新地址无效"));
        return;
    }

    if (manifestUrl.isLocalFile()) {
        QFile f(manifestUrl.toLocalFile());
        if (!f.open(QIODevice::ReadOnly)) {
            emit updateError(tr("无法读取更新清单"));
            return;
        }
        const QByteArray payload = f.readAll();
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            emit updateError(tr("更新清单格式错误"));
            return;
        }
        const QJsonObject root = doc.object();
        const QString remoteVersion = root.value(QStringLiteral("version")).toString().trimmed();
        const QString packageUrl = root.value(QStringLiteral("url")).toString().trimmed();
        const QString sha = root.value(QStringLiteral("sha256")).toString().trimmed();
        const QString notes = root.value(QStringLiteral("notes")).toString().trimmed();
        const QString current = QCoreApplication::applicationVersion().trimmed();
        if (!isNewerVersion(current, remoteVersion)) {
            if (!silentIfLatest) {
                emit upToDate(current);
            }
            return;
        }
        if (packageUrl.isEmpty() || sha.isEmpty()) {
            emit updateError(tr("更新清单缺少下载地址或校验值"));
            return;
        }
        downloadPackage(packageUrl, sha, remoteVersion, notes);
        return;
    }

    QNetworkRequest req(manifestUrl);
    auto *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, silentIfLatest] {
        if (reply->error() != QNetworkReply::NoError) {
            // Fallback to local update metadata when GitHub is unreachable.
            const QUrl fallback(localManifestUrl());
            if (fallback.isLocalFile()) {
                QFile f(fallback.toLocalFile());
                if (f.open(QIODevice::ReadOnly)) {
                    const QByteArray payload = f.readAll();
                    QJsonParseError err;
                    const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
                    if (err.error == QJsonParseError::NoError && doc.isObject()) {
                        const QJsonObject root = doc.object();
                        const QString remoteVersion = root.value(QStringLiteral("version")).toString().trimmed();
                        const QString packageUrl = root.value(QStringLiteral("url")).toString().trimmed();
                        const QString sha = root.value(QStringLiteral("sha256")).toString().trimmed();
                        const QString notes = root.value(QStringLiteral("notes")).toString().trimmed();
                        const QString current = QCoreApplication::applicationVersion().trimmed();
                        if (isNewerVersion(current, remoteVersion) && !packageUrl.isEmpty() && !sha.isEmpty()) {
                            downloadPackage(packageUrl, sha, remoteVersion, notes);
                            reply->deleteLater();
                            return;
                        }
                    }
                }
            }
        }
        handleManifestReply(reply, silentIfLatest);
    });
}

void UpdateManager::handleManifestReply(QNetworkReply *reply, bool silentIfLatest) {
    const QByteArray payload = reply->readAll();
    if (reply->error() != QNetworkReply::NoError) {
        emit updateError(tr("检查更新失败：%1").arg(reply->errorString()));
        reply->deleteLater();
        return;
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        emit updateError(tr("更新清单解析失败"));
        reply->deleteLater();
        return;
    }
    const QJsonObject root = doc.object();
    const QString remoteVersion = root.value(QStringLiteral("version")).toString().trimmed();
    const QString packageUrl = root.value(QStringLiteral("url")).toString().trimmed();
    const QString sha = root.value(QStringLiteral("sha256")).toString().trimmed();
    const QString notes = root.value(QStringLiteral("notes")).toString().trimmed();
    const QString current = QCoreApplication::applicationVersion().trimmed();

    if (!isNewerVersion(current, remoteVersion)) {
        if (!silentIfLatest) {
            emit upToDate(current);
        }
        reply->deleteLater();
        return;
    }
    if (packageUrl.isEmpty() || sha.isEmpty()) {
        emit updateError(tr("更新清单缺少下载地址或校验值"));
        reply->deleteLater();
        return;
    }
    reply->deleteLater();
    downloadPackage(packageUrl, sha, remoteVersion, notes);
}

void UpdateManager::downloadPackage(const QString &url, const QString &expectedSha, const QString &version, const QString &notes) {
    const QUrl packageUrl(url);
    if (!packageUrl.isValid()) {
        emit updateError(tr("更新包地址无效"));
        return;
    }

    if (packageUrl.isLocalFile()) {
        const QString packagePath = packageUrl.toLocalFile();
        const QString actual = sha256ForFile(packagePath);
        if (actual.compare(expectedSha, Qt::CaseInsensitive) != 0) {
            emit updateError(tr("更新包校验失败"));
            return;
        }
        emit updateReady(version, packagePath, notes);
        return;
    }

    const QString cacheRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/updates");
    QDir().mkpath(cacheRoot);
    const QString filePath = cacheRoot + QStringLiteral("/InkFlow-%1.zip").arg(version);

    QNetworkRequest req(packageUrl);
    auto *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, filePath, expectedSha, version, notes] {
        const QByteArray payload = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            emit updateError(tr("下载更新包失败：%1").arg(reply->errorString()));
            reply->deleteLater();
            return;
        }
        QFile out(filePath);
        if (!out.open(QIODevice::WriteOnly)) {
            emit updateError(tr("无法写入更新包缓存"));
            reply->deleteLater();
            return;
        }
        out.write(payload);
        out.close();

        const QString actual = sha256ForFile(filePath);
        if (actual.compare(expectedSha, Qt::CaseInsensitive) != 0) {
            QFile::remove(filePath);
            emit updateError(tr("更新包校验失败"));
            reply->deleteLater();
            return;
        }
        emit updateReady(version, filePath, notes);
        reply->deleteLater();
    });
}

bool UpdateManager::isNewerVersion(const QString &current, const QString &remote) {
    const auto parse = [](const QString &v) {
        QString cleaned = v.trimmed();
        if (cleaned.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
            cleaned.remove(0, 1);
        }
        const QStringList parts = cleaned.split(QLatin1Char('.'));
        QList<int> nums;
        nums.reserve(parts.size());
        for (const QString &p : parts) {
            nums.push_back(p.toInt());
        }
        return nums;
    };

    QList<int> a = parse(current);
    QList<int> b = parse(remote);
    const int n = qMax(a.size(), b.size());
    a.resize(n);
    b.resize(n);
    for (int i = 0; i < n; ++i) {
        if (b[i] > a[i]) {
            return true;
        }
        if (b[i] < a[i]) {
            return false;
        }
    }
    return false;
}

QString UpdateManager::sha256ForFile(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&f)) {
        return {};
    }
    return QString::fromLatin1(hash.result().toHex());
}
