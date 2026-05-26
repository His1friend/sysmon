# sysmon — 系统资源监控面板

Qt6 桌面应用，实时监控 CPU / 内存 / 温度 / 负载。

## 功能

| 组件 | 数据源 | 显示 |
|------|--------|------|
| CPU 图表 | /proc/stat（差分） | 滚动折线图 0~100% |
| 内存面板 | /proc/meminfo | 进度条 + 总量/已用/缓存 |
| CPU 温度 | /sys hwmon (k10temp/coretemp) | 温度计 0~100°C |
| 核显温度 | /sys hwmon (amdgpu) | 温度计 |
| 独显温度 | nvidia-smi (多传感器) | 核心/显存/利用率 |
| 系统负载 | /proc/loadavg | 1/5/15min |

## 架构

```
┌──────────────────────────────────┐
│ QMainWindow                     │
│  ┌────────────────────┬───────┐ │
│  │ CpuChart (QtCharts) │ Mem   │ │
│  │ 60s 滚动折线图       │ Temp  │ │
│  └────────────────────┴───────┘ │
│  QTimer 1s → /proc + /sys + nvidia-smi │
└──────────────────────────────────┘
```

## 构建

```bash
mkdir build && cd build
cmake .. && make -j$(nproc)
./sysmon
```

## 要求

- Qt 6.10+ (Core, Widgets, Charts)
- Linux (依赖 /proc 和 /sys 文件系统)
- nvidia-smi（独显温度，可选）
