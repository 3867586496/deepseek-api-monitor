#include "mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QApplication>
#include <QSettings>
#include <QDir>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QCloseEvent>
#include <QMessageBox>
#include <QStyle>
#include <QFrame>
#include <QGraphicsDropShadowEffect>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_apiClient = new ApiClient(this);
    setupUI();
    setupTrayIcon();
    loadSettings();
    loadData();

    connect(m_apiClient, &ApiClient::balanceUpdated,
            this, &MainWindow::onBalanceUpdated);
    connect(m_apiClient, &ApiClient::requestError,
            this, &MainWindow::onRequestError);
    connect(m_apiClient, &ApiClient::requestStarted,
            this, &MainWindow::onRequestStarted);
    connect(m_apiClient, &ApiClient::requestFinished,
            this, &MainWindow::onRequestFinished);
}

MainWindow::~MainWindow()
{
    saveData();
    saveSettings();
}

void MainWindow::setupUI()
{
    auto *centralWidget = new QWidget;
    setCentralWidget(centralWidget);

    // Main scroll area for smaller screens — everything still fits 700px min height
    auto *outerLayout = new QHBoxLayout(centralWidget);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto *innerWidget = new QWidget;
    auto *mainLayout = new QVBoxLayout(innerWidget);
    mainLayout->setContentsMargins(20, 16, 20, 16);
    mainLayout->setSpacing(14);
    outerLayout->addWidget(innerWidget);

    // ── Header ──
    auto *headerLayout = new QHBoxLayout;
    auto *titleLabel = new QLabel(QString::fromUtf8("\U0001F4CA DeepSeek API Monitor"));
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet("color: #1a1a2e; padding: 4px 0;");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();

    auto *statusBadge = new QFrame;
    statusBadge->setObjectName("statusBadge");
    statusBadge->setStyleSheet(
        "QFrame#statusBadge {"
        "  background-color: #e8f5e9; border-radius: 16px; padding: 6px 14px;"
        "}");
    auto *badgeLayout = new QHBoxLayout(statusBadge);
    badgeLayout->setContentsMargins(0, 0, 0, 0);
    auto *badgeDot = new QLabel(QString::fromUtf8("\u25CF"));
    badgeDot->setObjectName("badgeDot");
    badgeDot->setStyleSheet("color: #4caf50; font-size: 14px;");
    badgeDot->setFixedWidth(20);
    badgeLayout->addWidget(badgeDot);

    m_statusLabel = new QLabel(QString::fromUtf8("\u7B49\u5F85\u8FDE\u63A5"));
    m_statusLabel->setStyleSheet("color: #2e7d32; font-size: 12px; font-weight: 600;");
    badgeLayout->addWidget(m_statusLabel);
    headerLayout->addWidget(statusBadge);
    mainLayout->addLayout(headerLayout);

    // ── Balance Cards Row ──
    auto *cardsLayout = new QHBoxLayout;
    cardsLayout->setSpacing(14);

    auto makeCard = [this](const QString &objName, const QString &title, const QColor &accent)
        -> std::pair<QGroupBox*, QLabel*> {
        auto *card = new QGroupBox(title);
        card->setObjectName(objName);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        auto *lay = new QVBoxLayout(card);
        lay->setContentsMargins(12, 6, 12, 8);
        auto *val = new QLabel(QString::fromUtf8("--"));
        QFont f = val->font();
        f.setPointSize(24);
        f.setBold(true);
        val->setFont(f);
        val->setAlignment(Qt::AlignCenter);
        val->setStyleSheet(QString("color: %1;").arg(accent.name()));
        lay->addWidget(val);
        return {card, val};
    };

    auto [totalCard, totalVal] = makeCard(
        "totalCard", QString::fromUtf8("\U0001F4B0 \u603B\u4F59\u989D"), QColor("#1a73e8"));
    m_totalBalanceLabel = totalVal;
    cardsLayout->addWidget(totalCard);

    auto [grantedCard, grantedVal] = makeCard(
        "grantedCard", QString::fromUtf8("\U0001F381 \u8D60\u9001\u4F59\u989D"), QColor("#e67e22"));
    m_grantedBalanceLabel = grantedVal;
    cardsLayout->addWidget(grantedCard);

    auto [toppedCard, toppedVal] = makeCard(
        "toppedCard", QString::fromUtf8("\U0001F4E5 \u5145\u503C\u4F59\u989D"), QColor("#27ae60"));
    m_toppedUpLabel = toppedVal;
    cardsLayout->addWidget(toppedCard);

    auto [statusCard, statusVal] = makeCard(
        "statusCard", QString::fromUtf8("\u26A1 \u72B6\u6001"), QColor("#8e44ad"));
    // Override status card's inner label to hold two rows
    auto *statusInnerLayout = statusCard->layout();
    // Remove the auto-added label
    QLayoutItem *item;
    while ((item = statusInnerLayout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }
    m_statusLabel = new QLabel(QString::fromUtf8("\u7B49\u5F85\u8FDE\u63A5"));
    m_statusLabel->setObjectName("statusCardLabel");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("color: #8e44ad; font-size: 16px; font-weight: bold;");
    statusInnerLayout->addWidget(m_statusLabel);

    // Usage delta below cards
    m_usageDeltaLabel = new QLabel(QString::fromUtf8("\u672C\u6B21\u4F1A\u8BDD: --"));
    m_usageDeltaLabel->setAlignment(Qt::AlignCenter);
    m_usageDeltaLabel->setStyleSheet(
        "color: #e65100; font-size: 11px; font-weight: 600;"
        "background-color: #fff3e0; border-radius: 8px; padding: 3px 12px;");
    m_usageDeltaLabel->setFixedHeight(24);
    statusInnerLayout->addWidget(m_usageDeltaLabel);

    // Update time
    m_lastUpdateLabel = new QLabel(QString::fromUtf8("\u4E0A\u6B21\u66F4\u65B0: --"));
    m_lastUpdateLabel->setAlignment(Qt::AlignCenter);
    m_lastUpdateLabel->setStyleSheet("color: #95a5a6; font-size: 10px; padding-top: 2px;");
    statusInnerLayout->addWidget(m_lastUpdateLabel);
    cardsLayout->addWidget(statusCard);

    mainLayout->addLayout(cardsLayout);

    // ── Chart Section ──
    auto *chartGroup = new QGroupBox(QString::fromUtf8("\U0001F4C8 \u4F59\u989D\u8D70\u52BF"));
    auto *chartOuterLayout = new QVBoxLayout(chartGroup);
    chartOuterLayout->setContentsMargins(12, 12, 12, 8);

    auto *timeRangeLayout = new QHBoxLayout;
    timeRangeLayout->setSpacing(4);

    m_timeRangeGroup = new QButtonGroup(this);
    m_timeRangeGroup->setExclusive(true);

    auto makeRangeBtn = [this](const QString &text, int seconds) -> QPushButton* {
        auto *btn = new QPushButton(text);
        btn->setCheckable(true);
        btn->setProperty("class", "rangeBtn");
        btn->setFixedWidth(72);
        btn->setCursor(Qt::PointingHandCursor);
        m_timeRangeGroup->addButton(btn, seconds);
        return btn;
    };

    m_range1hBtn = makeRangeBtn(QString::fromUtf8("1\u5C0F\u65F6"), 3600);
    m_range6hBtn = makeRangeBtn(QString::fromUtf8("6\u5C0F\u65F6"), 21600);
    m_range24hBtn = makeRangeBtn(QString::fromUtf8("24\u5C0F\u65F6"), 86400);
    m_rangeAllBtn = makeRangeBtn(QString::fromUtf8("\u5168\u90E8"), 0);

    timeRangeLayout->addWidget(m_range1hBtn);
    timeRangeLayout->addWidget(m_range6hBtn);
    timeRangeLayout->addWidget(m_range24hBtn);
    timeRangeLayout->addWidget(m_rangeAllBtn);
    timeRangeLayout->addStretch();
    chartOuterLayout->addLayout(timeRangeLayout);

    m_chart = new BalanceChart;
    m_chart->setMinimumHeight(220);
    m_chart->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    chartOuterLayout->addWidget(m_chart);

    // Connect AFTER m_chart is created
    connect(m_timeRangeGroup, &QButtonGroup::idToggled,
            this, &MainWindow::onTimeRangeClicked);
    m_rangeAllBtn->setChecked(true);

    mainLayout->addWidget(chartGroup, 1);  // stretch factor 1 — chart gets extra space

    // ── History Table ──
    auto *historyGroup = new QGroupBox(QString::fromUtf8("\U0001F4CB \u4F59\u989D\u5386\u53F2\u8BB0\u5F55"));
    auto *historyLayout = new QVBoxLayout(historyGroup);
    historyLayout->setContentsMargins(12, 12, 12, 8);

    m_historyTable = new QTableWidget(0, 4);
    m_historyTable->setHorizontalHeaderLabels({
        QString::fromUtf8("\u65F6\u95F4"), QString::fromUtf8("\u603B\u4F59\u989D"),
        QString::fromUtf8("\u8D60\u9001\u4F59\u989D"), QString::fromUtf8("\u5145\u503C\u4F59\u989D")});
    m_historyTable->horizontalHeader()->setStretchLastSection(true);
    m_historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_historyTable->setAlternatingRowColors(true);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->verticalHeader()->setDefaultSectionSize(30);
    m_historyTable->setShowGrid(false);
    m_historyTable->setMinimumHeight(120);
    historyLayout->addWidget(m_historyTable);

    auto *historyBtnLayout = new QHBoxLayout;
    m_clearHistoryBtn = new QPushButton(QString::fromUtf8("\U0001F5D1 \u6E05\u7A7A\u5386\u53F2"));
    m_clearHistoryBtn->setObjectName("dangerBtn");
    m_clearHistoryBtn->setCursor(Qt::PointingHandCursor);
    connect(m_clearHistoryBtn, &QPushButton::clicked, this, [this]() {
        m_history.clear();
        m_historyTable->setRowCount(0);
        m_chart->clear();
        m_hasInitialBalance = false;
        m_initialBalance = -1.0;
        m_usageDeltaLabel->setText(QString::fromUtf8("\u672C\u6B21\u4F1A\u8BDD: --"));
        QFile::remove(dataFilePath());
    });
    historyBtnLayout->addStretch();
    historyBtnLayout->addWidget(m_clearHistoryBtn);
    historyLayout->addLayout(historyBtnLayout);
    mainLayout->addWidget(historyGroup);

    // ── Controls ──
    auto *controlGroup = new QGroupBox(QString::fromUtf8("\u2699 \u8BBE\u7F6E"));
    auto *controlLayout = new QHBoxLayout(controlGroup);
    controlLayout->setContentsMargins(16, 14, 16, 12);
    controlLayout->setSpacing(10);

    // API Key row
    controlLayout->addWidget(new QLabel("API Key:"));
    m_apiKeyEdit = new QLineEdit;
    m_apiKeyEdit->setEchoMode(QLineEdit::Password);
    m_apiKeyEdit->setPlaceholderText(QString::fromUtf8("\u8F93\u5165 DeepSeek API Key..."));
    m_apiKeyEdit->setMinimumWidth(260);
    m_apiKeyEdit->setFixedHeight(34);
    connect(m_apiKeyEdit, &QLineEdit::editingFinished,
            this, &MainWindow::onApiKeyChanged);
    controlLayout->addWidget(m_apiKeyEdit, 1);

    auto *toggleKeyBtn = new QPushButton(QString::fromUtf8("\U0001F441 \u663E\u793A"));
    toggleKeyBtn->setCheckable(true);
    toggleKeyBtn->setCursor(Qt::PointingHandCursor);
    toggleKeyBtn->setFixedHeight(34);
    connect(toggleKeyBtn, &QPushButton::toggled, this, [this, toggleKeyBtn](bool checked) {
        m_apiKeyEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
        toggleKeyBtn->setText(checked ? QString::fromUtf8("\U0001F648 \u9690\u85CF")
                                      : QString::fromUtf8("\U0001F441 \u663E\u793A"));
    });
    controlLayout->addWidget(toggleKeyBtn);

    // Separator
    auto *sep1 = new QFrame;
    sep1->setFrameShape(QFrame::VLine);
    sep1->setStyleSheet("color: #e0e5eb;");
    controlLayout->addWidget(sep1);

    controlLayout->addWidget(new QLabel(QString::fromUtf8("\u5237\u65B0\u95F4\u9694:")));
    m_intervalSpin = new QSpinBox;
    m_intervalSpin->setRange(3, 300);
    m_intervalSpin->setValue(10);
    m_intervalSpin->setSuffix(QString::fromUtf8(" \u79D2"));
    m_intervalSpin->setFixedHeight(34);
    m_intervalSpin->setFixedWidth(80);
    connect(m_intervalSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onIntervalChanged);
    controlLayout->addWidget(m_intervalSpin);

    m_autoRefreshBtn = new QPushButton(QString::fromUtf8("\u25B6 \u5F00\u59CB\u76D1\u63A7"));
    m_autoRefreshBtn->setObjectName("primaryBtn");
    m_autoRefreshBtn->setCheckable(true);
    m_autoRefreshBtn->setCursor(Qt::PointingHandCursor);
    m_autoRefreshBtn->setFixedHeight(34);
    connect(m_autoRefreshBtn, &QPushButton::toggled,
            this, &MainWindow::onAutoRefreshToggled);
    controlLayout->addWidget(m_autoRefreshBtn);

    m_refreshBtn = new QPushButton(QString::fromUtf8("\U0001F504 \u624B\u52A8\u5237\u65B0"));
    m_refreshBtn->setObjectName("refreshBtn");
    m_refreshBtn->setCursor(Qt::PointingHandCursor);
    m_refreshBtn->setFixedHeight(34);
    connect(m_refreshBtn, &QPushButton::clicked,
            this, &MainWindow::onRefreshClicked);
    controlLayout->addWidget(m_refreshBtn);

    // Separator
    auto *sep2 = new QFrame;
    sep2->setFrameShape(QFrame::VLine);
    sep2->setStyleSheet("color: #e0e5eb;");
    controlLayout->addWidget(sep2);

    m_autoStartCheck = new QCheckBox(QString::fromUtf8("\u5F00\u673A\u81EA\u542F"));
    m_autoStartCheck->setCursor(Qt::PointingHandCursor);
    connect(m_autoStartCheck, &QCheckBox::toggled,
            this, &MainWindow::onAutoStartToggled);
    controlLayout->addWidget(m_autoStartCheck);

    controlLayout->addStretch();
    mainLayout->addWidget(controlGroup);
}

void MainWindow::setupTrayIcon()
{
    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setIcon(qApp->style()->standardIcon(QStyle::SP_ComputerIcon));
    m_trayIcon->setToolTip("DeepSeek API Monitor");

    m_trayMenu = new QMenu(this);
    m_trayMenu->addAction(QString::fromUtf8("\u663E\u793A\u7A97\u53E3"), this, &MainWindow::show);
    m_trayMenu->addAction(QString::fromUtf8("\u624B\u52A8\u5237\u65B0"), this, &MainWindow::onRefreshClicked);
    m_trayMenu->addSeparator();
    auto *quitAction = m_trayMenu->addAction(QString::fromUtf8("\u9000\u51FA"));
    connect(quitAction, &QAction::triggered, this, [this]() {
        m_apiClient->stopAutoRefresh();
        saveData();
        saveSettings();
        qApp->quit();
    });

    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->show();

    connect(m_trayIcon, &QSystemTrayIcon::activated,
            this, &MainWindow::trayIconActivated);
}

void MainWindow::loadSettings()
{
    QSettings settings;
    QString apiKey = settings.value("api/key").toString();
    if (!apiKey.isEmpty()) {
        m_apiKeyEdit->setText(apiKey);
        m_apiClient->setApiKey(apiKey);
    }
    int interval = settings.value("api/interval", 10).toInt();
    m_intervalSpin->setValue(interval);
    m_apiClient->setRefreshInterval(interval);

    QByteArray geometry = settings.value("window/geometry").toByteArray();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }

    bool autoStart = settings.value("app/autostart", false).toBool();
    m_autoStartCheck->setChecked(autoStart);
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue("api/key", m_apiClient->apiKey());
    settings.setValue("api/interval", m_apiClient->refreshInterval());
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("app/autostart", m_autoStartCheck->isChecked());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_trayIcon && m_trayIcon->isVisible()) {
        saveData();
        hide();
        m_trayIcon->showMessage("DeepSeek Monitor",
            QString::fromUtf8("\u5E94\u7528\u5DF2\u6700\u5C0F\u5316\u5230\u7CFB\u7EDF\u6258\u76D8\uFF0C\u4ECD\u5728\u540E\u53F0\u76D1\u63A7\u3002"),
            QSystemTrayIcon::Information, 2000);
        event->ignore();
    }
}

void MainWindow::onBalanceUpdated(const BalanceData &data)
{
    if (!data.valid) {
        updateStatusIndicator(false, QString::fromUtf8("\u83B7\u53D6\u5931\u8D25"));
        return;
    }

    QString currencySymbol = (data.currency == "CNY") ? "\u00A5" : "$";

    m_totalBalanceLabel->setText(currencySymbol
                                 + QString::number(data.totalBalance, 'f', 2));
    m_grantedBalanceLabel->setText(currencySymbol
                                   + QString::number(data.grantedBalance, 'f', 2));
    m_toppedUpLabel->setText(currencySymbol
                             + QString::number(data.toppedUpBalance, 'f', 2));

    // Update status badge
    QString statusText = data.isAvailable
        ? QString::fromUtf8("\u4F59\u989D\u5145\u8DB3") : QString::fromUtf8("\u4F59\u989D\u4E0D\u8DB3");
    QColor statusColor = data.isAvailable ? QColor("#2e7d32") : QColor("#c62828");
    m_statusLabel->setText(statusText);
    m_statusLabel->setStyleSheet(QString("color: %1; font-size: 14px; font-weight: bold;")
                                .arg(statusColor.name()));

    // Update the badge dot
    QFrame *badge = centralWidget()->findChild<QFrame*>("statusBadge");
    if (badge) {
        badge->setStyleSheet(QString(
            "QFrame#statusBadge {"
            "  background-color: %1; border-radius: 16px; padding: 6px 14px;"
            "}").arg(data.isAvailable ? "#e8f5e9" : "#fce4ec"));
        QLabel *dot = badge->findChild<QLabel*>("badgeDot");
        if (dot) dot->setStyleSheet(QString("color: %1; font-size: 14px;")
                                    .arg(data.isAvailable ? "#4caf50" : "#f44336"));
    }

    m_lastUpdateLabel->setText(QString::fromUtf8("\u4E0A\u6B21\u66F4\u65B0: ")
                               + data.timestamp.toString("HH:mm:ss"));

    if (!m_hasInitialBalance) {
        m_initialBalance = data.totalBalance;
        m_hasInitialBalance = true;
    }
    double delta = data.totalBalance - m_initialBalance;
    if (delta < -0.0001) {
        m_usageDeltaLabel->setText(QString::fromUtf8("\u672C\u6B21\u4F1A\u8BDD: -%1%2")
                                  .arg(currencySymbol).arg(-delta, 0, 'f', 4));
    } else if (delta > 0.0001) {
        m_usageDeltaLabel->setText(QString::fromUtf8("\u672C\u6B21\u4F1A\u8BDD: +%1%2")
                                  .arg(currencySymbol).arg(delta, 0, 'f', 4));
    } else {
        m_usageDeltaLabel->setText(QString::fromUtf8("\u672C\u6B21\u4F1A\u8BDD: \u65E0\u53D8\u5316"));
    }

    m_chart->addDataPoint(data.timestamp, data.totalBalance);

    m_history.append(data);
    if (m_history.size() > 500) m_history.removeFirst();

    m_historyTable->setRowCount(0);
    m_historyTable->setRowCount(m_history.size());
    for (int i = 0; i < m_history.size(); ++i) {
        const auto &h = m_history[i];
        auto *timeItem = new QTableWidgetItem(h.timestamp.toString("yyyy-MM-dd HH:mm:ss"));
        timeItem->setForeground(QColor("#7f8c8d"));
        m_historyTable->setItem(i, 0, timeItem);

        auto *totalItem = new QTableWidgetItem(currencySymbol + QString::number(h.totalBalance, 'f', 2));
        totalItem->setForeground(QColor("#1a73e8"));
        totalItem->setFont(QFont(m_historyTable->font().family(), -1, QFont::Bold));
        m_historyTable->setItem(i, 1, totalItem);

        m_historyTable->setItem(i, 2,
            new QTableWidgetItem(currencySymbol + QString::number(h.grantedBalance, 'f', 2)));
        m_historyTable->setItem(i, 3,
            new QTableWidgetItem(currencySymbol + QString::number(h.toppedUpBalance, 'f', 2)));
    }
    m_historyTable->scrollToBottom();

    saveData();
    updateStatusIndicator(true, QString::fromUtf8("\u8FDE\u63A5\u6B63\u5E38"));
}

void MainWindow::onRequestError(const QString &error)
{
    m_statusLabel->setText(QString::fromUtf8("\u8BF7\u6C42\u5931\u8D25"));
    m_statusLabel->setStyleSheet("color: #c62828; font-size: 14px; font-weight: bold;");
    m_lastUpdateLabel->setText(QString::fromUtf8("\u9519\u8BEF: ") + error);
}

void MainWindow::onRequestStarted()
{
    m_refreshBtn->setEnabled(false);
    m_refreshBtn->setText(QString::fromUtf8("\u23F3 \u8BF7\u6C42\u4E2D..."));
}

void MainWindow::onRequestFinished()
{
    m_refreshBtn->setEnabled(true);
    m_refreshBtn->setText(QString::fromUtf8("\U0001F504 \u624B\u52A8\u5237\u65B0"));
}

void MainWindow::onRefreshClicked()
{
    QString key = m_apiKeyEdit->text().trimmed();
    if (!key.isEmpty()) {
        m_apiClient->setApiKey(key);
        saveSettings();
    }
    m_apiClient->refreshNow();
}

void MainWindow::onAutoRefreshToggled(bool checked)
{
    if (checked) {
        QString key = m_apiKeyEdit->text().trimmed();
        m_apiClient->setApiKey(key);
        if (key.isEmpty()) {
            m_autoRefreshBtn->setChecked(false);
            QMessageBox::warning(this, QString::fromUtf8("\u63D0\u793A"),
                QString::fromUtf8("\u8BF7\u5148\u8BBE\u7F6E API Key \u540E\u518D\u5F00\u59CB\u76D1\u63A7"));
            return;
        }
        saveSettings();
        m_apiClient->startAutoRefresh();
        m_autoRefreshBtn->setText(QString::fromUtf8("\u23F9 \u505C\u6B62\u76D1\u63A7"));
        m_intervalSpin->setEnabled(false);
        m_apiKeyEdit->setEnabled(false);
    } else {
        m_apiClient->stopAutoRefresh();
        m_autoRefreshBtn->setText(QString::fromUtf8("\u25B6 \u5F00\u59CB\u76D1\u63A7"));
        m_intervalSpin->setEnabled(true);
        m_apiKeyEdit->setEnabled(true);
    }
}

void MainWindow::onIntervalChanged(int seconds)
{
    m_apiClient->setRefreshInterval(seconds);
}

void MainWindow::onApiKeyChanged()
{
    m_apiClient->setApiKey(m_apiKeyEdit->text().trimmed());
    saveSettings();
}

void MainWindow::onAutoStartToggled(bool checked)
{
    applyAutoStart(checked);
    saveSettings();
}

void MainWindow::onTimeRangeClicked(int seconds)
{
    m_chart->setTimeRange(seconds);
}

void MainWindow::trayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick) {
        show();
        activateWindow();
    }
}

void MainWindow::updateStatusIndicator(bool ok, const QString &statusText)
{
    Q_UNUSED(ok);
    if (m_trayIcon) {
        m_trayIcon->setToolTip(QString("DeepSeek API Monitor - %1").arg(statusText));
    }
}

void MainWindow::applyAutoStart(bool enable)
{
    QSettings runSettings(
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        QSettings::NativeFormat);
    if (enable) {
        QString appPath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        runSettings.setValue("DeepSeekMonitor", appPath);
    } else {
        runSettings.remove("DeepSeekMonitor");
    }
}

bool MainWindow::isAutoStart() const
{
    QSettings runSettings(
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
        QSettings::NativeFormat);
    return runSettings.contains("DeepSeekMonitor");
}

QString MainWindow::dataFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/balance_history.json";
}

void MainWindow::saveData()
{
    if (m_history.isEmpty()) return;

    QJsonObject root;
    root["version"] = 1;
    root["initial_balance"] = m_initialBalance;
    root["has_initial_balance"] = m_hasInitialBalance;

    QJsonArray records;
    int start = qMax(0, m_history.size() - 500);
    for (int i = start; i < m_history.size(); ++i) {
        const auto &h = m_history[i];
        QJsonObject rec;
        rec["timestamp"] = h.timestamp.toString(Qt::ISODate);
        rec["total"] = h.totalBalance;
        rec["granted"] = h.grantedBalance;
        rec["topped_up"] = h.toppedUpBalance;
        rec["available"] = h.isAvailable;
        rec["currency"] = h.currency;
        records.append(rec);
    }
    root["records"] = records;

    QJsonDocument doc(root);
    QFile file(dataFilePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(doc.toJson(QJsonDocument::Compact));
        file.close();
    }
}

void MainWindow::loadData()
{
    QFile file(dataFilePath());
    if (!file.open(QIODevice::ReadOnly)) return;

    QByteArray raw = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError) return;

    QJsonObject root = doc.object();
    if (root["version"].toInt() != 1) return;

    m_initialBalance = root["initial_balance"].toDouble(-1.0);
    m_hasInitialBalance = root["has_initial_balance"].toBool(false);

    QJsonArray records = root["records"].toArray();
    if (records.isEmpty()) return;

    m_history.clear();
    m_history.reserve(records.size());
    for (const auto &val : records) {
        QJsonObject rec = val.toObject();
        BalanceData d;
        d.timestamp = QDateTime::fromString(rec["timestamp"].toString(), Qt::ISODate);
        d.totalBalance = rec["total"].toDouble();
        d.grantedBalance = rec["granted"].toDouble();
        d.toppedUpBalance = rec["topped_up"].toDouble();
        d.isAvailable = rec["available"].toBool();
        d.currency = rec["currency"].toString("CNY");
        d.valid = true;
        m_history.append(d);
    }

    m_chart->clear();
    for (const auto &h : m_history) {
        m_chart->addDataPoint(h.timestamp, h.totalBalance);
    }

    if (m_history.isEmpty()) return;

    QString currencySymbol = m_history.first().currency == "CNY" ? "\u00A5" : "$";
    m_historyTable->setRowCount(0);
    m_historyTable->setRowCount(m_history.size());
    for (int i = 0; i < m_history.size(); ++i) {
        const auto &h = m_history[i];
        m_historyTable->setItem(i, 0,
            new QTableWidgetItem(h.timestamp.toString("yyyy-MM-dd HH:mm:ss")));
        auto *totalItem = new QTableWidgetItem(currencySymbol + QString::number(h.totalBalance, 'f', 2));
        totalItem->setFont(QFont(m_historyTable->font().family(), -1, QFont::Bold));
        m_historyTable->setItem(i, 1, totalItem);
        m_historyTable->setItem(i, 2,
            new QTableWidgetItem(currencySymbol + QString::number(h.grantedBalance, 'f', 2)));
        m_historyTable->setItem(i, 3,
            new QTableWidgetItem(currencySymbol + QString::number(h.toppedUpBalance, 'f', 2)));
    }
    m_historyTable->scrollToBottom();

    const auto &last = m_history.last();
    m_totalBalanceLabel->setText(currencySymbol + QString::number(last.totalBalance, 'f', 2));
    m_grantedBalanceLabel->setText(currencySymbol + QString::number(last.grantedBalance, 'f', 2));
    m_toppedUpLabel->setText(currencySymbol + QString::number(last.toppedUpBalance, 'f', 2));
    m_lastUpdateLabel->setText(QString::fromUtf8("\u4E0A\u6B21\u66F4\u65B0: ")
                               + last.timestamp.toString("HH:mm:ss"));

    if (m_hasInitialBalance) {
        double delta = last.totalBalance - m_initialBalance;
        if (delta < -0.0001) {
            m_usageDeltaLabel->setText(QString::fromUtf8("\u5386\u53F2\u7D2F\u8BA1\u4F7F\u7528: %1%2")
                                      .arg(currencySymbol).arg(-delta, 0, 'f', 4));
        } else if (delta > 0.0001) {
            m_usageDeltaLabel->setText(QString::fromUtf8("\u5386\u53F2\u7D2F\u8BA1\u589E\u52A0: %1%2")
                                      .arg(currencySymbol).arg(delta, 0, 'f', 4));
        }
    }
}
