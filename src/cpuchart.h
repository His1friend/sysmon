#pragma once

#include <QWidget>
#include <QtCharts>
#include <QTimer>
#include <QVBoxLayout>

/**
 * CpuChart — CPU 使用率实时折线图（滚动 60 秒窗口）
 */
class CpuChart : public QWidget {
    Q_OBJECT
public:
    explicit CpuChart(QWidget* parent = nullptr);

public slots:
    void addDataPoint(double usage);

private:
    QChartView*    chartView_  = nullptr;
    QChart*        chart_      = nullptr;
    QLineSeries*   series_     = nullptr;
    QValueAxis*    axisY_      = nullptr;
    QDateTimeAxis* axisX_      = nullptr;

    static constexpr int MAX_POINTS = 60;
    int pointCount_ = 0;
};
