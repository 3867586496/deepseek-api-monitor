#ifndef APICLIENT_H
#define APICLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QDateTime>
#include <QJsonObject>

// 余额数据结构
struct BalanceData {
    bool isAvailable = false;
    QString currency = "CNY";
    double totalBalance = 0.0;
    double grantedBalance = 0.0;
    double toppedUpBalance = 0.0;
    QDateTime timestamp;
    bool valid = false;
    QString errorMessage;
};

class ApiClient : public QObject
{
    Q_OBJECT
public:
    explicit ApiClient(QObject *parent = nullptr);

    void setApiKey(const QString &key);
    QString apiKey() const;

    void setBaseUrl(const QString &url);

    void setRefreshInterval(int seconds);
    int refreshInterval() const;

    void startAutoRefresh();
    void stopAutoRefresh();
    bool isAutoRefresh() const;

public slots:
    void refreshNow();

signals:
    void balanceUpdated(const BalanceData &data);
    void requestError(const QString &error);
    void requestStarted();
    void requestFinished();

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_manager;
    QTimer *m_timer;
    QString m_apiKey;
    QString m_baseUrl;
    int m_intervalSec;
    bool m_autoRefresh;
    QNetworkReply *m_currentReply = nullptr;
};

#endif // APICLIENT_H
