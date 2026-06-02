#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QSystemTrayIcon>
#include <QButtonGroup>
#include <QMenu>

#include "apiclient.h"
#include "balancechart.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onBalanceUpdated(const BalanceData &data);
    void onRequestError(const QString &error);
    void onRequestStarted();
    void onRequestFinished();
    void onRefreshClicked();
    void onAutoRefreshToggled(bool checked);
    void onIntervalChanged(int seconds);
    void onApiKeyChanged();
    void onAutoStartToggled(bool checked);
    void onTimeRangeClicked(int seconds);
    void trayIconActivated(QSystemTrayIcon::ActivationReason reason);

private:
    void setupUI();
    void setupTrayIcon();
    void loadSettings();
    void saveSettings();
    void saveData();
    void loadData();
    QString dataFilePath() const;
    void updateStatusIndicator(bool ok, const QString &statusText);
    void applyAutoStart(bool enable);
    bool isAutoStart() const;

    ApiClient *m_apiClient = nullptr;
    BalanceChart *m_chart = nullptr;

    QLabel *m_totalBalanceLabel = nullptr;
    QLabel *m_grantedBalanceLabel = nullptr;
    QLabel *m_toppedUpLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_lastUpdateLabel = nullptr;
    QLabel *m_usageDeltaLabel = nullptr;

    QTableWidget *m_historyTable = nullptr;

    QLineEdit *m_apiKeyEdit = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QPushButton *m_autoRefreshBtn = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QPushButton *m_clearHistoryBtn = nullptr;

    QCheckBox *m_autoStartCheck = nullptr;
    QButtonGroup *m_timeRangeGroup = nullptr;
    QPushButton *m_range1hBtn = nullptr;
    QPushButton *m_range6hBtn = nullptr;
    QPushButton *m_range24hBtn = nullptr;
    QPushButton *m_rangeAllBtn = nullptr;

    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayMenu = nullptr;

    QVector<BalanceData> m_history;
    double m_initialBalance = -1.0;
    bool m_hasInitialBalance = false;
};

#endif
