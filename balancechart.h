#ifndef BALANCECHART_H
#define BALANCECHART_H

#include <QWidget>
#include <QVector>
#include <QDateTime>
#include <QPointF>

// 单个数据点
struct ChartPoint {
    QDateTime time;
    double value;
};

class BalanceChart : public QWidget
{
    Q_OBJECT
public:
    explicit BalanceChart(QWidget *parent = nullptr);

    void addDataPoint(const QDateTime &time, double value);
    void clear();

    void setLineColor(const QColor &color);
    void setGridColor(const QColor &color);
    void setMaxPoints(int max);

    // 时间范围过滤：seconds=0 显示全部，>0 则只显示最近 N 秒
    void setTimeRange(qint64 seconds);
    qint64 timeRange() const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QRectF chartRect() const;

    QVector<ChartPoint> m_data;
    QColor m_lineColor;
    QColor m_gridColor;
    QColor m_bgColor;
    QColor m_pointColor;
    QColor m_fillTopColor;      // 渐变填充上端
    QColor m_fillBotColor;      // 渐变填充下端
    int m_maxPoints;
    qint64 m_timeRangeSecs = 0;  // 0 = 显示全部
};

#endif // BALANCECHART_H
