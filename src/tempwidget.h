#pragma once

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include "sysinfo.h"

class TempWidget : public QWidget {
    Q_OBJECT
public:
    explicit TempWidget(QWidget* parent = nullptr);

public slots:
    void updateTemps(int cpuMilliC, int igpuMilliC, int dgpuMilliC);
    void updateDgpu(const SysInfo::DgpuInfo& info);

private:
    QProgressBar* barCpu_  = nullptr;
    QProgressBar* barIgpu_ = nullptr;
    QProgressBar* barDgpu_ = nullptr;
    QLabel* labelCpu_  = nullptr;
    QLabel* labelIgpu_ = nullptr;
    QLabel* labelDgpu_ = nullptr;
};
