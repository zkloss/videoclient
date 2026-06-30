#include "networkmanager.h"
#include <QDebug>
#include <iostream>

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent)
{
    m_networkManager = new QNetworkAccessManager(this);
    // 可配置的API地址，请修改这里使用可用的接口
    // 常用免费CMS API格式: xxx.com/api.php/provide/vod/
    m_apiUrl = "http://cj.lziapi.com/api.php/provide/vod/";
}

NetworkManager::~NetworkManager()
{
}

void NetworkManager::searchVideo(const QString &keyword)
{
    QString url = m_apiUrl + "?ac=detail&wd=" + QUrl::toPercentEncoding(keyword);
    QNetworkReply *reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
    connect(reply, &QNetworkReply::finished, this, &NetworkManager::onSearchReplyFinished);
}

void NetworkManager::getPlayUrl(const QString &id)
{
    QString url = m_apiUrl + "?ac=detail&id=" + id;
    QNetworkReply *reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
    connect(reply, &QNetworkReply::finished, this, &NetworkManager::onPlayUrlReplyFinished);
}

void NetworkManager::onSearchReplyFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    QByteArray data = reply->readAll();
    reply->deleteLater();

    QList<VideoResult> results;

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isObject()) {
        QJsonObject obj = doc.object();
        if (obj.contains("list") && obj["list"].isArray()) {
            QJsonArray list = obj["list"].toArray();
            for (int i = 0; i < list.size(); ++i) {
                QJsonObject item = list[i].toObject();
                VideoResult result;
                result.title = item["vod_name"].toString();
                result.url = item["vod_id"].toString();
                result.pic = item["vod_pic"].toString();
                result.actor = item["vod_actor"].toString();
                result.year = item["vod_year"].toString();
                result.type = item["type_name"].toString();
                results.append(result);
            }
        }
    }

    emit searchFinished(results);
}

void NetworkManager::onPlayUrlReplyFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    QByteArray data = reply->readAll();
    reply->deleteLater();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isObject()) {
        QJsonObject obj = doc.object();
        if (obj.contains("list") && obj["list"].isArray()) {
            QJsonArray list = obj["list"].toArray();
            if (list.size() > 0) {
                QJsonObject item = list[0].toObject();
                QString playUrl = item["vod_play_url"].toString();
                if (!playUrl.isEmpty()) {
                    QStringList allEpisodes;
                    QStringList parts = playUrl.split("$$$");
                    for (int i = 0; i < parts.size(); ++i) {
                        QString part = parts[i];
                        QStringList episodes = part.split("#");
                        for (int j = 0; j < episodes.size(); ++j) {
                            QString ep = episodes[j];
                            int idx = ep.indexOf("https://");
                            if (idx >= 0) {
                                QString m3u8Url = ep.mid(idx);
                                m3u8Url = m3u8Url.split("#").first();
                                m3u8Url = m3u8Url.split("$").first();
                                m3u8Url = m3u8Url.trimmed();
                                if (m3u8Url.contains("index.m3u8") && m3u8Url.startsWith("https://")) {
                                    allEpisodes.append(m3u8Url);
                                }
                            }
                        }
                    }

                    if (!allEpisodes.isEmpty()) {
                        emit episodesReady(allEpisodes);
                        emit playUrlReady(allEpisodes.first());
                        return;
                    }
                    emit playUrlError("未找到可用视频地址");
                    return;
                }
            }
        }
    }

    emit playUrlError("获取播放地址失败");
}
