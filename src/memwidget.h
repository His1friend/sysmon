#pragma once

#include <QWidget>
#include <QProgressBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QGridLayout>

/**
 * MemWidget — 内存使用率面板
 *
 * 显示：总量 / 已用 / 可用 / 缓存
 */
class MemWidget : public QWidget {
    Q_OBJECT
public:
    explicit MemWidget(QWidget* parent = nullptr);

public slots:
    void updateMemory(unsigned long long total_kb,
                      unsigned long long free_kb,
                      unsigned long long avail_kb,
                      unsigned long long buffers_kb,
                      unsigned long long cached_kb);

private:
    QProgressBar* barUsed_     = nullptr;
    QProgressBar* barCached_   = nullptr;
    QLabel*       labelTotal_  = nullptr;
    QLabel*       labelUsed_   = nullptr;
    QLabel*       labelAvail_  = nullptr;
    QLabel*       labelCached_ = nullptr;

    static QString fmtKB(unsigned long long kb);
};
