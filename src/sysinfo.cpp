#include "sysinfo.h"
#include <cstdio>
#include <cstring>
#include <chrono>
#include <unistd.h>

// 用标准 C FILE* 读一行
static bool readLine(FILE* f, char* buf, size_t size) {
    if (!fgets(buf, static_cast<int>(size), f)) return false;
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
    return true;
}

// 从 "key:    value unit" 格式中提取 unsigned long long
static unsigned long long extractULL(const char* line) {
    const char* p = strchr(line, ':');
    if (!p) return 0;
    ++p;
    while (*p == ' ' || *p == '\t') ++p;
    return strtoull(p, nullptr, 10);
}

SysInfo::CpuTimes SysInfo::sampleCpu() {
    CpuTimes t;
    FILE* f = fopen("/proc/stat", "r");
    if (!f) return t;

    char buf[512];
    if (!readLine(f, buf, sizeof(buf))) { fclose(f); return t; }
    fclose(f);

    if (strncmp(buf, "cpu ", 4) != 0) return t;

    const char* p = buf + 4;
    unsigned long long* fields[] = {&t.user, &t.nice, &t.system, &t.idle,
                                     &t.iowait, &t.irq, &t.softirq, &t.steal};
    for (int i = 0; i < 8; ++i) {
        while (*p == ' ') ++p;
        if (*p < '0' || *p > '9') break;
        *fields[i] = strtoull(p, const_cast<char**>(&p), 10);
    }

    return t;
}

double SysInfo::cpuUsage(const CpuTimes& prev, const CpuTimes& curr) {
    auto total_diff = curr.total() - prev.total();
    auto idle_diff  = curr.idle_total() - prev.idle_total();
    if (total_diff == 0) return 0.0;
    return 100.0 * (1.0 - static_cast<double>(idle_diff) / total_diff);
}

SysInfo::MemInfo SysInfo::readMemInfo() {
    MemInfo m;
    FILE* f = fopen("/proc/meminfo", "r");
    if (!f) return m;

    char buf[256];
    while (readLine(f, buf, sizeof(buf))) {
        if (strncmp(buf, "MemTotal:", 9) == 0)
            m.total = extractULL(buf);
        else if (strncmp(buf, "MemFree:", 8) == 0)
            m.free = extractULL(buf);
        else if (strncmp(buf, "MemAvailable:", 13) == 0)
            m.available = extractULL(buf);
        else if (strncmp(buf, "Buffers:", 8) == 0)
            m.buffers = extractULL(buf);
        else if (strncmp(buf, "Cached:", 7) == 0)
            m.cached = extractULL(buf);
    }
    fclose(f);
    return m;
}

SysInfo::LoadAvg SysInfo::readLoadAvg() {
    LoadAvg l;
    FILE* f = fopen("/proc/loadavg", "r");
    if (!f) return l;

    char buf[128];
    if (readLine(f, buf, sizeof(buf))) {
        sscanf(buf, "%lf %lf %lf", &l.avg1, &l.avg5, &l.avg15);
    }
    fclose(f);
    return l;
}

int SysInfo::cpuCores() {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? static_cast<int>(n) : 4;
}

// ---- 温度读取 ----

static int readHwmonTemp(const char* hwmonName) {
    char path[256];
    for (int i = 0; i < 16; ++i) {
        snprintf(path, sizeof(path), "/sys/class/hwmon/hwmon%d/name", i);
        FILE* f = fopen(path, "r");
        if (!f) continue;

        char name[64] = {0};
        fgets(name, sizeof(name), f);
        fclose(f);

        size_t len = strlen(name);
        if (len > 0 && name[len-1] == '\n') name[len-1] = '\0';

        if (strcmp(name, hwmonName) != 0) continue;

        snprintf(path, sizeof(path), "/sys/class/hwmon/hwmon%d/temp1_input", i);
        f = fopen(path, "r");
        if (!f) continue;

        int temp = -1;
        fscanf(f, "%d", &temp);
        fclose(f);
        return temp;
    }
    return -1;
}

int SysInfo::cpuTemp() {
    int t = readHwmonTemp("k10temp");
    if (t >= 0) return t;
    t = readHwmonTemp("coretemp");
    if (t >= 0) return t;
    t = readHwmonTemp("acpitz");
    if (t >= 0) return t;
    FILE* f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (f) { fscanf(f, "%d", &t); fclose(f); }
    return t;
}

int SysInfo::igpuTemp() {
    int t = readHwmonTemp("amdgpu");
    return t;
}

SysInfo::DgpuInfo SysInfo::dgpuInfo() {
    DgpuInfo info;

    // 2 秒缓存：避免每 1 秒阻塞 UI 调 nvidia-smi
    static DgpuInfo cached;
    static auto lastCall = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastCall).count();
    if (elapsed < 2000 && cached.coreTemp >= 0) {
        return cached;
    }
    lastCall = now;

    // 一次查询所有 NVIDIA GPU 字段
    FILE* p = popen(
        "nvidia-smi --query-gpu=temperature.gpu,temperature.memory,utilization.gpu,utilization.memory"
        " --format=csv,noheader,nounits 2>/dev/null", "r");
    if (p) {
        int tGpu = -1, tMem = -1, util = -1, memUtil = -1;
        if (fscanf(p, "%d, %d, %d, %d", &tGpu, &tMem, &util, &memUtil) >= 1) {
            if (tGpu > 0)  info.coreTemp    = tGpu  * 1000;
            if (tMem > 0)  info.memTemp     = tMem  * 1000;
            if (util >= 0) info.utilPct     = util;
            if (memUtil >= 0) info.memUtilPct = memUtil;
        }
        pclose(p);
    }

    cached = info;
    return info;
}
