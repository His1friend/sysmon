#pragma once

#include <QMainWindow>
#include <QTimer>
#include <QLabel>
#include "cpuchart.h"
#include "memwidget.h"
#include "tempwidget.h"
#include "sysinfo.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onTick();

private:
    QTimer*     timer_       = nullptr;
    CpuChart*   cpuChart_    = nullptr;
    MemWidget*  memWidget_   = nullptr;
    TempWidget* tempWidget_  = nullptr;
    QLabel*     labelCores_  = nullptr;
    QLabel*     labelLoad_   = nullptr;

    SysInfo::CpuTimes prevCpu_;
    bool firstSample_ = true;
};
