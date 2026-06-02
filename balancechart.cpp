#include "balancechart.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QtMath>

BalanceChart::BalanceChart(QWidget *parent)
    : QWidget(parent)
    , m_lineColor(26, 115, 232)          // #1a73e8 — modern blue accent
    , m_gridColor(233, 237, 242)         // soft grid
    , m_bgColor(255, 255, 255)
    , m_pointColor(26, 115, 232)
    , m_fillTopColor(26, 115, 232, 40)
    , m_fillBotColor(26, 115, 232, 5)
    , m_maxPoints(300)
{
    setMinimumHeight(150);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BalanceChart::addDataPoint(const QDateTime &time, double value)
{
    m_data.append({time, value});
    while (m_data.size() > m_maxPoints) {
        m_data.removeFirst();
    }
    update();
}

void BalanceChart::clear()
{
    m_data.clear();
    update();
}

void BalanceChart::setLineColor(const QColor &color)
{
    m_lineColor = color;
    m_pointColor = color;
    m_fillTopColor = QColor(color.red(), color.green(), color.blue(), 40);
    m_fillBotColor = QColor(color.red(), color.green(), color.blue(), 5);
    update();
}

void BalanceChart::setGridColor(const QColor &color)     { m_gridColor = color; update(); }
void BalanceChart::setMaxPoints(int max)                  { m_maxPoints = qMax(10, max); update(); }
void BalanceChart::setTimeRange(qint64 seconds)           { m_timeRangeSecs = seconds; update(); }
qint64 BalanceChart::timeRange() const                    { return m_timeRangeSecs; }

QRectF BalanceChart::chartRect() const
{
    // Leave space for Y labels on left, X on bottom, range label on top-right
    return QRectF(58, 8, width() - 66, height() - 28);
}

void BalanceChart::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRectF rect = chartRect();

    // Card-like background with subtle border
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_bgColor);
    painter.drawRoundedRect(this->rect().adjusted(0, 0, 0, 2), 8, 8);

    if (m_data.size() < 2) {
        painter.setPen(QColor("#bdc3c7"));
        QFont hintFont("Microsoft YaHei", 12);
        painter.setFont(hintFont);
        painter.drawText(rect, Qt::AlignCenter,
            QString::fromUtf8("\U0001F4CA \u7B49\u5F85\u6570\u636E... (\u81F3\u5C11\u9700\u8981 2 \u4E2A\u6570\u636E\u70B9)"));
        return;
    }

    // ── Value range ──
    double minVal = m_data.first().value;
    double maxVal = m_data.first().value;
    for (const auto &pt : m_data) {
        if (pt.value < minVal) minVal = pt.value;
        if (pt.value > maxVal) maxVal = pt.value;
    }
    if (maxVal - minVal < 0.01) {
        double mid = (minVal + maxVal) / 2.0;
        minVal = mid - 0.5;
        maxVal = mid + 0.5;
    }
    double range = maxVal - minVal;
    minVal -= range * 0.12;
    maxVal += range * 0.12;
    range = maxVal - minVal;

    // ── Time range ──
    qint64 tMax = m_data.last().time.toMSecsSinceEpoch();
    qint64 tMin = m_timeRangeSecs > 0
        ? tMax - m_timeRangeSecs * 1000
        : m_data.first().time.toMSecsSinceEpoch();

    int firstVisible = 0;
    while (firstVisible < m_data.size() &&
           m_data[firstVisible].time.toMSecsSinceEpoch() < tMin)
        ++firstVisible;
    if (m_data.size() - firstVisible < 2) {
        firstVisible = qMax(0, m_data.size() - 2);
        tMin = m_data[firstVisible].time.toMSecsSinceEpoch();
    }
    double tRange = qMax(tMax - tMin, (qint64)1000);

    bool showDate = (tMax - tMin > 24 * 3600 * 1000) ||
                    (m_data[firstVisible].time.date() != m_data.last().time.date());
    QString timeFormat = showDate ? "MM-dd\nHH:mm" : "HH:mm";

    // ── Grid ──
    int gridLines = 4;
    QFont labelFont("Microsoft YaHei", 8);
    for (int i = 0; i <= gridLines; ++i) {
        double y = rect.bottom() - (rect.height() * i / gridLines);
        double val = minVal + range * i / gridLines;

        painter.setPen(QPen(m_gridColor, 1, Qt::SolidLine));
        painter.drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));

        painter.setPen(QColor("#95a5a6"));
        painter.setFont(labelFont);
        QRectF labelRect(rect.left() - 56, y - 7, 54, 14);
        painter.drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(val, 'f', 2));
    }

    // ── X labels ──
    int visibleCount = m_data.size() - firstVisible;
    int xLabelCount = qMin(5, visibleCount);
    for (int i = 0; i < xLabelCount; ++i) {
        int idx = (i == xLabelCount - 1)
            ? (m_data.size() - 1)
            : (firstVisible + visibleCount * i / (xLabelCount - 1));
        if (idx < firstVisible || idx >= m_data.size()) continue;
        double x = rect.left() + rect.width()
                   * (m_data[idx].time.toMSecsSinceEpoch() - tMin) / tRange;

        QFont xFont("Microsoft YaHei", 7);
        painter.setFont(xFont);
        painter.setPen(QColor("#95a5a6"));
        // Split multi-line format if needed
        QString labelText = m_data[idx].time.toString(timeFormat);
        QRectF labelRect(x - 45, rect.bottom() + 3, 90, 26);
        painter.drawText(labelRect, Qt::AlignHCenter | Qt::AlignTop, labelText);
    }

    // ── Range label ──
    if (m_timeRangeSecs > 0) {
        QFont hintFont("Microsoft YaHei", 7);
        painter.setFont(hintFont);
        painter.setPen(QColor("#b0b8c1"));
        QString rangeLabel;
        if (m_timeRangeSecs >= 86400)
            rangeLabel = QString::fromUtf8("\u6700\u8FD1 %1 \u5929").arg(m_timeRangeSecs / 86400);
        else if (m_timeRangeSecs >= 3600)
            rangeLabel = QString::fromUtf8("\u6700\u8FD1 %1 \u5C0F\u65F6").arg(m_timeRangeSecs / 3600);
        painter.drawText(QRectF(rect.right() - 90, rect.top() - 4, 88, 14),
                         Qt::AlignRight | Qt::AlignTop, rangeLabel);
    }

    // ── Visible value range (recalculate for zoomed view) ──
    double visMin = m_data[firstVisible].value;
    double visMax = m_data[firstVisible].value;
    for (int i = firstVisible; i < m_data.size(); ++i) {
        if (m_data[i].value < visMin) visMin = m_data[i].value;
        if (m_data[i].value > visMax) visMax = m_data[i].value;
    }
    if (visMax - visMin < 0.01) {
        double mid = (visMin + visMax) / 2.0;
        visMin = mid - 0.5;
        visMax = mid + 0.5;
    }
    double visRange = visMax - visMin;
    visMin -= visRange * 0.12;
    visMax += visRange * 0.12;
    visRange = visMax - visMin;

    // ── Build path ──
    QPainterPath linePath;
    QPainterPath fillPath;
    bool first = true;
    for (int i = firstVisible; i < m_data.size(); ++i) {
        const auto &pt = m_data[i];
        double x = rect.left() + rect.width()
                   * (pt.time.toMSecsSinceEpoch() - tMin) / tRange;
        double y = rect.bottom() - rect.height() * (pt.value - visMin) / visRange;
        if (first) {
            linePath.moveTo(x, y);
            fillPath.moveTo(x, rect.bottom());
            fillPath.lineTo(x, y);
            first = false;
        } else {
            linePath.lineTo(x, y);
            fillPath.lineTo(x, y);
        }
    }
    // Close fill
    double lastX = rect.left() + rect.width()
                   * (m_data.last().time.toMSecsSinceEpoch() - tMin) / tRange;
    fillPath.lineTo(lastX, rect.bottom());
    fillPath.closeSubpath();

    // ── Gradient fill ──
    QLinearGradient gradient(0, rect.top(), 0, rect.bottom());
    gradient.setColorAt(0.0, m_fillTopColor);
    gradient.setColorAt(1.0, m_fillBotColor);
    painter.setBrush(gradient);
    painter.setPen(Qt::NoPen);
    painter.drawPath(fillPath);

    // ── Line ──
    QPen linePen(m_lineColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(linePen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(linePath);

    // ── End point ──
    if (!m_data.isEmpty()) {
        double lastVal = m_data.last().value;
        double lx = rect.left() + rect.width()
                    * (m_data.last().time.toMSecsSinceEpoch() - tMin) / tRange;
        double ly = rect.bottom() - rect.height() * (lastVal - visMin) / visRange;

        // Outer halo
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(m_lineColor.red(), m_lineColor.green(),
                                m_lineColor.blue(), 30));
        painter.drawEllipse(QPointF(lx, ly), 10, 10);

        // White ring
        painter.setBrush(Qt::white);
        painter.setPen(QPen(m_lineColor, 2.5));
        painter.drawEllipse(QPointF(lx, ly), 6, 6);

        // Solid center
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_lineColor);
        painter.drawEllipse(QPointF(lx, ly), 3.5, 3.5);

        // Value label
        QFont valFont("Microsoft YaHei", 9, QFont::Bold);
        painter.setFont(valFont);
        painter.setPen(QColor("#2c3e50"));
        QRectF valRect(lx - 50, ly - 28, 100, 18);
        painter.drawText(valRect, Qt::AlignCenter,
                        QString::number(lastVal, 'f', 2));
    }
}

void BalanceChart::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update();
}
