# sysmon — 系统资源监控面板

Qt6 桌面应用，实时监控 CPU 使用率、内存占用、CPU/核显/独显温度、系统负载。

---

## 目录

- [使用环境](#使用环境)
- [快速开始](#快速开始)
- [部署](#部署)
- [使用指南](#使用指南)
- [设计概念](#设计概念)
- [架构图](#架构图)
- [数据流图](#数据流图)
- [采样流程](#采样流程)
- [组件说明](#组件说明)
- [项目结构](#项目结构)

---

## 使用环境

| 项目 | 要求 |
|------|------|
| 操作系统 | Linux (需要 /proc 和 /sys 文件系统) |
| 编译器 | g++ 13+ 或 clang 16+ (C++20) |
| 构建工具 | CMake 3.16+ |
| Qt | Qt 6.10+ (Core, Widgets, Charts) |
| 可选 | nvidia-smi (独显温度) |

```bash
# Debian/Ubuntu
sudo apt install build-essential cmake qt6-base-dev qt6-charts-dev
```

---

## 快速开始

```bash
git clone <repo-url>
cd sysmon
mkdir build && cd build
cmake .. && make -j$(nproc)
./sysmon
```

---

## 部署

### 构建 Release 版本

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
sudo cp sysmon /usr/local/bin/
```

### 桌面快捷方式

```ini
# ~/.local/share/applications/sysmon.desktop
[Desktop Entry]
Name=System Monitor
Comment=实时系统资源监控
Exec=/usr/local/bin/sysmon
Type=Application
Categories=System;Monitor;
```

---

## 使用指南

### 界面布局

```
┌──────────────────────────────────────────────────────┐
│  CPU 核心: 16    负载: 1.23 / 0.89 / 0.56           │
├────────────────────────────────┬─────────────────────┤
│                                │  内存               │
│   CPU 使用率                   │  ████████░░ 21%     │
│   100% ┤                  ╱╲  │  缓存               │
│    50% ┤    ╱╲   ╱╲  ╱╲╱     │  ████░░░░░░ 11%     │
│     0% ┤────┴────┴─────────   │                     │
│        └── 时间 ──→            │  总量: 22.2 GB      │
│                                │  已用: 4.7 GB       │
│                                │  可用: 19.7 GB      │
│                                │  缓存: 2.6 GB       │
│                                ├─────────────────────┤
│                                │  温度               │
│                                │  CPU: 42.9°C ████   │
│                                │  核显: 41.0°C ███   │
│                                │  独显: 37.0°C ██    │
│                                │        GPU 10%      │
└────────────────────────────────┴─────────────────────┘
```

### 监控指标

| 指标 | 数据源 | 刷新频率 | 显示方式 |
|------|--------|----------|----------|
| CPU 使用率 | /proc/stat (差分) | 1 秒 | 滚动折线图 (60s 窗口) |
| 内存总量/已用/缓存 | /proc/meminfo | 1 秒 | QProgressBar + 标签 |
| 系统负载 | /proc/loadavg | 1 秒 | 三值标签 |
| CPU 温度 | /sys/class/hwmon (k10temp/coretemp) | 1 秒 | 温度计 |
| 核显温度 | /sys/class/hwmon (amdgpu) | 1 秒 | 温度计 |
| 独显温度 | nvidia-smi | 2 秒缓存 | 温度计 + 利用率 |

---

## 设计概念

### 采样差分法 (CPU 使用率)

CPU 使用率不能直接读取，需要两次采样计算差分：

```
第1次采样: cpu_total_1 = user + nice + system + idle + iowait + ...
第2次采样 (1秒后): cpu_total_2 = ...

使用率 = 100% × (1 - (idle_2 - idle_1) / (total_2 - total_1))
```

### 温度传感器发现策略

```
尝试 k10temp (AMD CPU)
  → 失败 → 尝试 coretemp (Intel CPU)
    → 失败 → 尝试 acpitz (ACPI)
      → 失败 → /sys/class/thermal/thermal_zone0

核显: 直接读 amdgpu hwmon (APU 集成显卡)
独显: nvidia-smi --query-gpu=temperature.gpu
```

### 滚动窗口

CPU 图表只保留最近 60 个采样点（60 秒），超过的自动移除：

```
series_[0] ← 60秒前               series_[59] ← 当前
  │                                      │
  └──────────────────────────────────────┘
           每次 append() 后滚动
```

---

## 架构图

```
┌──────────────────────────────────────────────────┐
│                 sysmon                            │
│                                                   │
│  ┌────────────────────────────────────────────┐  │
│  │           MainWindow (QMainWindow)         │  │
│  │                                            │  │
│  │  ┌──────────────────────────────────────┐ │  │
│  │  │  QTimer (1000ms)                     │ │  │
│  │  │    ↓ timeout()                       │ │  │
│  │  │    onTick()                          │ │  │
│  │  │      ├── SysInfo::sampleCpu()        │ │  │
│  │  │      ├── SysInfo::cpuUsage()         │ │  │
│  │  │      ├── SysInfo::readMemInfo()      │ │  │
│  │  │      ├── SysInfo::readLoadAvg()      │ │  │
│  │  │      ├── SysInfo::cpuTemp()          │ │  │
│  │  │      ├── SysInfo::igpuTemp()         │ │  │
│  │  │      └── SysInfo::dgpuInfo()         │ │  │
│  │  └──────────────────────────────────────┘ │  │
│  │                                            │  │
│  │  ┌──────────────┐  ┌───────────────────┐  │  │
│  │  │  CpuChart    │  │  MemWidget        │  │  │
│  │  │  QChart      │  │  QProgressBar x2  │  │  │
│  │  │  QLineSeries │  │  QLabel x4        │  │  │
│  │  │  QValueAxis  │  ├───────────────────┤  │  │
│  │  │  QDateTimeAxis│  │  TempWidget      │  │  │
│  │  └──────────────┘  │  QProgressBar x3  │  │  │
│  │                     │  QLabel x3        │  │  │
│  │                     └───────────────────┘  │  │
│  └────────────────────────────────────────────┘  │
└──────────────────────────────────────────────────┘
```

---

## 数据流图

### CPU 使用率采样流程

```
  QTimer (1s)
      │
      ▼
  onTick()
      │
      ├── sampleCpu()
      │     │
      │     │  fopen("/proc/stat")
      │     │  fgets("cpu  15277 298 10016 3507172 ...")
      │     │  strtoull() × 8 字段
      │     │
      │     └── CpuTimes { user, nice, system, idle, ... }
      │
      ├── cpuUsage(prev, curr)
      │     │
      │     │  total_diff = curr.total() - prev.total()
      │     │  idle_diff  = curr.idle_total() - prev.idle_total()
      │     │
      │     └── 100.0 * (1.0 - idle_diff / total_diff)
      │
      └── cpuChart_->addDataPoint(usage%)
            │
            ├── series_->append(timestamp, usage)
            ├── if count > 60: series_->remove(0)
            └── axisX_->setRange(now-60s, now)  ← 滚动窗口
```

### 温度采样流程 (三路并行)

```
  onTick()
      │
      ├── cpuTemp()
      │     └── scan /sys/class/hwmon/hwmon*/name
      │           ├── "k10temp" → read temp1_input → 42875 (milli°C)
      │           ├── "coretemp" → ...
      │           └── thermal_zone0 → ...
      │
      ├── igpuTemp()
      │     └── scan /sys/class/hwmon/hwmon*/name
      │           └── "amdgpu" → read temp1_input → 41000 (milli°C)
      │
      └── dgpuInfo() [2s 缓存]
            ├── popen("nvidia-smi --query-gpu=temperature.gpu,temperature.memory,...")
            ├── fscanf("%d, %d, %d, %d") → {core, mem, util, memUtil}
            └── 转换为毫摄氏度 (×1000)
```

---

## 采样流程

### 内存采样

```
  onTick()
      │
      └── readMemInfo()
            │
            │  fopen("/proc/meminfo")
            │  while (fgets(line)):
            │    ├── "MemTotal:"  → extractULL() → total_kb
            │    ├── "MemFree:"   → extractULL() → free_kb
            │    ├── "MemAvailable:" → extractULL() → avail_kb
            │    ├── "Buffers:"   → extractULL() → buffers_kb
            │    └── "Cached:"    → extractULL() → cached_kb
            │
            └── MemInfo { total, free, available, buffers, cached }
                  │
                  ▼
            memWidget_->updateMemory(...)
                  │
                  ├── used = total - free
                  ├── cached_total = buffers + cached
                  ├── barUsed_->setValue(used * 100 / total)
                  ├── barCached_->setValue(cached_total * 100 / total)
                  └── labels: fmtKB() 转换 GB/MB/kB
```

### 首次采样处理

```
  第 0 秒 (首次):
    sampleCpu() → prevCpu_ = curr
    firstSample_ = true → 跳过 chart 更新 (需要两个采样点)

  第 1 秒:
    sampleCpu() → curr
    firstSample_ = false
    cpuUsage(prev, curr) → 使用率 %
    chart->addDataPoint(usage%)
    prevCpu_ = curr

  第 2 秒起: 正常循环
```

---

## 组件说明

### SysInfo — /proc 文件系统读取器

```
SysInfo (纯静态方法, 纯 C I/O)
  ├── sampleCpu()       fopen("/proc/stat") + strtoull
  ├── cpuUsage()        差分计算使用率
  ├── readMemInfo()     fopen("/proc/meminfo") + extractULL
  ├── readLoadAvg()     fopen("/proc/loadavg") + sscanf
  ├── cpuCores()        sysconf(_SC_NPROCESSORS_ONLN)
  ├── cpuTemp()         scan hwmon for k10temp/coretemp
  ├── igpuTemp()        scan hwmon for amdgpu
  └── dgpuInfo()        2s cached popen("nvidia-smi...")
```

### CpuChart — CPU 实时折线图

```
CpuChart : QWidget
  ├── QChart        图表容器
  ├── QLineSeries   数据序列 (60 点滚动窗口)
  ├── QDateTimeAxis X 轴 (mm:ss 格式)
  ├── QValueAxis    Y 轴 (0~100%)
  └── QChartView    渲染视图
```

### MemWidget — 内存面板

```
MemWidget : QWidget
  ├── QProgressBar × 2  已用 / 缓存
  ├── QLabel × 4        总量 / 已用 / 可用 / 缓存
  └── fmtKB()           智能单位转换 (kB→MB→GB)
```

### TempWidget — 温度面板

```
TempWidget : QWidget
  ├── QProgressBar × 3  CPU / 核显 / 独显
  ├── QLabel × 3        温度数值
  ├── QSS 渐变色: 绿→黄→红
  │   stop:0 #4CAF50, stop:0.5 #FFC107, stop:1 #F44336
  └── updateDgpu()      独显额外显示: 显存温度 + GPU 利用率
```

---

## 项目结构

```
sysmon/
├── CMakeLists.txt
├── README.md
└── src/
    ├── main.cpp            # QApplication 入口
    ├── mainwindow.h/cpp    # 主窗口: QTimer + QSplitter 布局
    ├── sysinfo.h/cpp       # /proc 读取 (纯 C I/O)
    ├── cpuchart.h/cpp      # CPU 折线图 (QtCharts)
    ├── memwidget.h/cpp     # 内存面板 (QProgressBar)
    └── tempwidget.h/cpp    # 温度面板 (三路温度)
```
