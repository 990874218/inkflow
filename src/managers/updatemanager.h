#pragma once

#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

class UpdateManager final : public QObject {
    Q_OBJECT

public:
    explicit UpdateManager(QObject *parent = nullptr);
    void setManifestUrl(const QString &urlOrPath);
    void checkForUpdates(bool silentIfLatest);

signals:
    void updateReady(const QString &version, const QString &packagePath, const QString &notes);
    void updateError(const QString &message);
    void upToDate(const QString &currentVersion);

private:
    void handleManifestReply(QNetworkReply *reply, bool silentIfLatest);
    void downloadPackage(const QString &url, const QString &expectedSha, const QString &version, const QString &notes);
    static bool isNewerVersion(const QString &current, const QString &remote);
    static QString sha256ForFile(const QString &path);

    QNetworkAccessManager *m_net = nullptr;
    QString m_manifestUrl;
};
