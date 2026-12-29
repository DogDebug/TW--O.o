#pragma once
#include <QObject>
#include <QStringList>
#include <atomic>

class Scanner : public QObject {
    Q_OBJECT
public:
    // 主线程只修改原子标记，扫描循环不必等待事件队列。
    void prepare() { stopped = false; }
    void cancel() { stopped = true; }
    void scan(QString folder, QString keyword);
signals:
    void batch(QStringList paths, int scanned, qint64 elapsedMs);
    void done(bool cancelled);
private:
    std::atomic_bool stopped{false};
};
