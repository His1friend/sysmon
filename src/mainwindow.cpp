#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QStatusBar>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("System Monitor — sysmon");
    resize(1000, 700);

    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* mainLayout = new QVBoxLayout(central);

    // ---- 顶部信息栏 ----
    auto* topBar = new QHBoxLayout();
    int cores = SysInfo::cpuCores();
    labelCores_ = new QLabel(QString("CPU 核心: %1").arg(cores));
    labelCores_->setStyleSheet("font-size: 14px; padding: 4px;");
    topBar->addWidget(labelCores_);

    labelLoad_ = new QLabel("负载: -");
    labelLoad_->setStyleSheet("font-size: 14px; padding: 4px;");
    topBar->addWidget(labelLoad_);
    topBar->addStretch();
    mainLayout->addLayout(topBar);

    // ---- 左右分栏 ----
    auto* splitter = new QSplitter(Qt::Horizontal);

    cpuChart_ = new CpuChart();
    splitter->addWidget(cpuChart_);

    // 右侧面板：内存 + 温度
    auto* rightPanel = new QWidget();
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    memWidget_ = new MemWidget();
    rightLayout->addWidget(memWidget_);

    tempWidget_ = new TempWidget();
    rightLayout->addWidget(tempWidget_);

    rightPanel->setMinimumWidth(280);
    rightPanel->setMaximumWidth(400);
    splitter->addWidget(rightPanel);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);

    statusBar()->showMessage("就绪 — 每 1 秒刷新");

    // ---- 定时器 ----
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &MainWindow::onTick);
    timer_->start(1000);
}

void MainWindow::onTick() {
    // CPU
    auto curr = SysInfo::sampleCpu();
    if (!firstSample_) {
        double usage = SysInfo::cpuUsage(prevCpu_, curr);
        cpuChart_->addDataPoint(usage);
    } else {
        firstSample_ = false;
    }
    prevCpu_ = curr;

    // 内存
    auto mem = SysInfo::readMemInfo();
    memWidget_->updateMemory(mem.total, mem.free, mem.available,
                              mem.buffers, mem.cached);

    // 温度
    tempWidget_->updateTemps(SysInfo::cpuTemp(), SysInfo::igpuTemp(), -1);
    tempWidget_->updateDgpu(SysInfo::dgpuInfo());

    // 负载
    auto load = SysInfo::readLoadAvg();
    labelLoad_->setText(QString("负载: %1 / %2 / %3")
                            .arg(load.avg1, 0, 'f', 2)
                            .arg(load.avg5, 0, 'f', 2)
                            .arg(load.avg15, 0, 'f', 2));
}
