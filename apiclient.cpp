#include "apiclient.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QNetworkRequest>
#include <QUrl>

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
    , m_timer(new QTimer(this))
    , m_baseUrl("https://api.deepseek.com")
    , m_intervalSec(10)
    , m_autoRefresh(false)
{
    connect(m_manager, &QNetworkAccessManager::finished,
            this, &ApiClient::onReplyFinished);
    connect(m_timer, &QTimer::timeout,
            this, &ApiClient::refreshNow);
}

void ApiClient::setApiKey(const QString &key)
{
    m_apiKey = key;
}

QString ApiClient::apiKey() const
{
    return m_apiKey;
}

void ApiClient::setBaseUrl(const QString &url)
{
    m_baseUrl = url;
}

void ApiClient::setRefreshInterval(int seconds)
{
    m_intervalSec = qMax(3, seconds);
    if (m_autoRefresh) {
        m_timer->setInterval(m_intervalSec * 1000);
    }
}

int ApiClient::refreshInterval() const
{
    return m_intervalSec;
}

void ApiClient::startAutoRefresh()
{
    m_autoRefresh = true;
    m_timer->start(m_intervalSec * 1000);
    refreshNow(); // 立即执行一次
}

void ApiClient::stopAutoRefresh()
{
    m_autoRefresh = false;
    m_timer->stop();
}

bool ApiClient::isAutoRefresh() const
{
    return m_autoRefresh;
}

void ApiClient::refreshNow()
{
    if (m_apiKey.isEmpty()) {
        emit requestError("请先设置 API Key");
        return;
    }

    // 避免重复请求
    if (m_currentReply && m_currentReply->isRunning()) {
        return;
    }

    emit requestStarted();

    QNetworkRequest request;
    request.setUrl(QUrl(m_baseUrl + "/user/balance"));
    request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());
    request.setRawHeader("Accept", "application/json");

    m_currentReply = m_manager->get(request);
}

void ApiClient::onReplyFinished(QNetworkReply *reply)
{
    // 清除当前请求引用
    if (reply != m_currentReply) {
        reply->deleteLater();
        return;
    }
    m_currentReply = nullptr;

    BalanceData data;
    data.timestamp = QDateTime::currentDateTime();

    if (reply->error() != QNetworkReply::NoError) {
        data.valid = false;
        data.errorMessage = reply->errorString();
        emit balanceUpdated(data);
        emit requestError("请求失败: " + reply->errorString());
        reply->deleteLater();
        emit requestFinished();
        return;
    }

    QByteArray body = reply->readAll();
    reply->deleteLater();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        data.valid = false;
        data.errorMessage = "JSON 解析错误: " + parseError.errorString();
        emit balanceUpdated(data);
        emit requestError(data.errorMessage);
        emit requestFinished();
        return;
    }

    QJsonObject root = doc.object();
    data.isAvailable = root["is_available"].toBool(false);

    QJsonArray infos = root["balance_infos"].toArray();
    if (infos.isEmpty()) {
        data.valid = false;
        data.errorMessage = "余额数据为空";
        emit balanceUpdated(data);
        emit requestError(data.errorMessage);
        emit requestFinished();
        return;
    }

    // 取第一个币种（通常是 CNY）
    QJsonObject info = infos[0].toObject();
    data.currency = info["currency"].toString("CNY");
    data.totalBalance = info["total_balance"].toString().toDouble();
    data.grantedBalance = info["granted_balance"].toString().toDouble();
    data.toppedUpBalance = info["topped_up_balance"].toString().toDouble();
    data.valid = true;

    emit balanceUpdated(data);
    emit requestFinished();
}
