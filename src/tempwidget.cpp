#include "tempwidget.h"

static void addTempRow(QVBoxLayout* layout, const QString& label,
                       QProgressBar*& bar, QLabel*& valLabel) {
    auto* row = new QHBoxLayout();
    row->addWidget(new QLabel(label));
    bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setTextVisible(true);
    bar->setFormat("-- °C");
    row->addWidget(bar);
    valLabel = new QLabel("--");
    row->addWidget(valLabel);
    layout->addLayout(row);
}

TempWidget::TempWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    auto* group = new QGroupBox("温度");
    auto* glayout = new QVBoxLayout(group);

    addTempRow(glayout, "CPU:",  barCpu_,  labelCpu_);
    addTempRow(glayout, "核显:", barIgpu_, labelIgpu_);

    // 独显：两行（核心/显存温度 + 利用率）
    auto* dgpuRow = new QHBoxLayout();
    dgpuRow->addWidget(new QLabel("独显:"));
    barDgpu_ = new QProgressBar();
    barDgpu_->setRange(0, 100);
    barDgpu_->setTextVisible(true);
    barDgpu_->setFormat("--");
    dgpuRow->addWidget(barDgpu_);
    labelDgpu_ = new QLabel("--");
    dgpuRow->addWidget(labelDgpu_);
    glayout->addLayout(dgpuRow);

    layout->addWidget(group);
    layout->addStretch();

    setStyleSheet(
        "QProgressBar { border: 1px solid #aaa; border-radius: 4px; text-align: center; }"
        "QProgressBar::chunk { background-color: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "   stop:0 #4CAF50, stop:0.5 #FFC107, stop:1 #F44336); }"
    );
}

static void setTemp(QProgressBar* bar, QLabel* label, int milliC) {
    if (milliC >= 0) {
        double c = milliC / 1000.0;
        bar->setValue(static_cast<int>(c));
        bar->setFormat(QString("%1 °C").arg(c, 0, 'f', 1));
        label->setText(QString("%1 °C").arg(c, 0, 'f', 1));
    } else {
        bar->setValue(0);
        bar->setFormat("N/A");
        label->setText("N/A");
    }
}

void TempWidget::updateTemps(int cpuMilliC, int igpuMilliC, int dgpuMilliC) {
    setTemp(barCpu_,  labelCpu_,  cpuMilliC);
    setTemp(barIgpu_, labelIgpu_, igpuMilliC);

    // 独显用 dgpuMilliC（兼容旧接口，实际通过 updateDgpu 获得更多数据）
    (void)dgpuMilliC;
}

void TempWidget::updateDgpu(const SysInfo::DgpuInfo& info) {
    if (info.coreTemp >= 0) {
        double coreC = info.coreTemp / 1000.0;
        double memC  = (info.memTemp >= 0) ? info.memTemp / 1000.0 : -1;

        QString text = QString("核心 %1°C").arg(coreC, 0, 'f', 1);
        if (memC >= 0) text += QString("  显存 %1°C").arg(memC, 0, 'f', 1);
        if (info.utilPct >= 0) text += QString("  GPU %1%").arg(info.utilPct);

        barDgpu_->setValue(static_cast<int>(coreC));
        barDgpu_->setFormat(text);
        labelDgpu_->setText(text);
    } else {
        barDgpu_->setValue(0);
        barDgpu_->setFormat("N/A");
        labelDgpu_->setText("N/A");
    }
}
