#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>

struct VideoResult {
    QString title;
    QString url;
    QString pic;
    QString actor;
    QString year;
    QString type;
    QStringList episodes;
};

class NetworkManager : public QObject
{
    Q_OBJECT
public:
    explicit NetworkManager(QObject *parent = nullptr);
    ~NetworkManager();

    void searchVideo(const QString &keyword);
    void getPlayUrl(const QString &id);

signals:
    void searchFinished(QList<VideoResult> results);
    void searchError(const QString &error);
    void playUrlReady(const QString &url);
    void playUrlError(const QString &error);
    void episodesReady(const QStringList &episodes);

private slots:
    void onSearchReplyFinished();
    void onPlayUrlReplyFinished();

private:
    QNetworkAccessManager *m_networkManager;
    QString m_apiUrl;
};

#endif // NETWORKMANAGER_H
