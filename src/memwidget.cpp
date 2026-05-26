#include "memwidget.h"
#include <QGroupBox>

MemWidget::MemWidget(QWidget* parent) : QWidget(parent) {
    auto* mainLayout = new QVBoxLayout(this);

    // ---- 总体使用率 ----
    auto* groupTop = new QGroupBox("内存");
    auto* topLayout = new QVBoxLayout(groupTop);

    barUsed_ = new QProgressBar();
    barUsed_->setRange(0, 100);
    barUsed_->setTextVisible(true);
    barUsed_->setFormat("已用: %p%");
    topLayout->addWidget(barUsed_);

    barCached_ = new QProgressBar();
    barCached_->setRange(0, 100);
    barCached_->setTextVisible(true);
    barCached_->setFormat("缓存: %p%");
    topLayout->addWidget(barCached_);

    mainLayout->addWidget(groupTop);

    // ---- 详情 ----
    auto* grid = new QGridLayout();
    grid->addWidget(new QLabel("总量:"), 0, 0);
    labelTotal_ = new QLabel("-");
    grid->addWidget(labelTotal_, 0, 1);

    grid->addWidget(new QLabel("已用:"), 1, 0);
    labelUsed_ = new QLabel("-");
    grid->addWidget(labelUsed_, 1, 1);

    grid->addWidget(new QLabel("可用:"), 2, 0);
    labelAvail_ = new QLabel("-");
    grid->addWidget(labelAvail_, 2, 1);

    grid->addWidget(new QLabel("缓存:"), 3, 0);
    labelCached_ = new QLabel("-");
    grid->addWidget(labelCached_, 3, 1);

    mainLayout->addLayout(grid);
    mainLayout->addStretch();
}

void MemWidget::updateMemory(unsigned long long total,
                              unsigned long long free,
                              unsigned long long avail,
                              unsigned long long buffers,
                              unsigned long long cached) {
    unsigned long long used   = total - free;
    unsigned long long cached_total = buffers + cached;

    int usedPct   = total > 0 ? static_cast<int>(used * 100 / total) : 0;
    int cachedPct = total > 0 ? static_cast<int>(cached_total * 100 / total) : 0;

    barUsed_->setValue(usedPct);
    barCached_->setValue(cachedPct);

    labelTotal_->setText(fmtKB(total));
    labelUsed_->setText(fmtKB(used) + QString(" (%1%)").arg(usedPct));
    labelAvail_->setText(fmtKB(avail));
    labelCached_->setText(fmtKB(cached_total));
}

QString MemWidget::fmtKB(unsigned long long kb) {
    if (kb >= 1024 * 1024)
        return QString::number(kb / (1024.0 * 1024.0), 'f', 1) + " GB";
    if (kb >= 1024)
        return QString::number(kb / 1024.0, 'f', 1) + " MB";
    return QString::number(kb) + " kB";
}
