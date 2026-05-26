#include "cpuchart.h"
#include <QDateTime>

CpuChart::CpuChart(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    series_ = new QLineSeries();
    series_->setName("CPU");

    chart_ = new QChart();
    chart_->addSeries(series_);
    chart_->setTitle("CPU 使用率");
    chart_->setAnimationOptions(QChart::NoAnimation);
    chart_->legend()->hide();

    axisX_ = new QDateTimeAxis();
    axisX_->setFormat("mm:ss");
    axisX_->setTitleText("时间");
    auto now = QDateTime::currentDateTime();
    axisX_->setRange(now.addSecs(-60), now);
    chart_->addAxis(axisX_, Qt::AlignBottom);
    series_->attachAxis(axisX_);

    axisY_ = new QValueAxis();
    axisY_->setRange(0, 100);
    axisY_->setTitleText("CPU %");
    chart_->addAxis(axisY_, Qt::AlignLeft);
    series_->attachAxis(axisY_);

    chartView_ = new QChartView(chart_);
    chartView_->setRenderHint(QPainter::Antialiasing);
    layout->addWidget(chartView_);
}

void CpuChart::addDataPoint(double usage) {
    auto now = QDateTime::currentDateTime();
    qreal x = static_cast<qreal>(now.toMSecsSinceEpoch());

    series_->append(x, usage);
    ++pointCount_;

    // 滚动：只保留最近 60 个点
    if (pointCount_ > MAX_POINTS) {
        series_->remove(0);
        --pointCount_;
    }

    // 更新 X 轴范围
    axisX_->setRange(now.addSecs(-60), now);
}
