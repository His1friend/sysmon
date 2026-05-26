#pragma once

/**
 * SysInfo — /proc 文件系统读取器（纯 C I/O）
 *
 * 数据来源：
 *   /proc/stat    → CPU 时间片（需要两次采样算使用率）
 *   /proc/meminfo → 内存信息
 *   /proc/loadavg → 系统负载
 */
class SysInfo {
public:
    struct CpuTimes {
        unsigned long long user    = 0;
        unsigned long long nice    = 0;
        unsigned long long system  = 0;
        unsigned long long idle    = 0;
        unsigned long long iowait  = 0;
        unsigned long long irq     = 0;
        unsigned long long softirq = 0;
        unsigned long long steal   = 0;

        unsigned long long total() const {
            return user + nice + system + idle + iowait + irq + softirq + steal;
        }
        unsigned long long idle_total() const {
            return idle + iowait;
        }
    };

    struct MemInfo {
        unsigned long long total     = 0;  // kB
        unsigned long long free      = 0;
        unsigned long long available = 0;
        unsigned long long buffers   = 0;
        unsigned long long cached    = 0;
    };

    struct LoadAvg {
        double avg1  = 0.0;
        double avg5  = 0.0;
        double avg15 = 0.0;
    };

    struct DgpuInfo {
        int coreTemp    = -1;  // GPU 核心 (milliC)
        int hotspotTemp = -1;  // 热点 (milliC)
        int memTemp     = -1;  // 显存 (milliC)
        int utilPct     = -1;  // GPU 利用率 %
        int memUtilPct  = -1;  // 显存利用率 %
    };

    static CpuTimes sampleCpu();
    static double cpuUsage(const CpuTimes& prev, const CpuTimes& curr);
    static MemInfo readMemInfo();
    static LoadAvg readLoadAvg();
    static int cpuCores();

    // 温度（毫摄氏度，除以 1000 = °C）
    static int cpuTemp();        // 返回 -1 表示不可用
    static int igpuTemp();       // 核显温度 (AMD/Intel)
    static DgpuInfo dgpuInfo();  // 独显完整信息 (NVIDIA/AMD)
};
