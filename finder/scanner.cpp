#include "scanner.h"
#include <QDirIterator>
#include <QElapsedTimer>

void Scanner::scan(QString folder, QString keyword)
{
    QElapsedTimer clock;
    clock.start();
    QDirIterator files(folder, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
    int scanned = 0;
    qint64 lastUpdate = 0;
    QStringList matches;
    while (!stopped && files.hasNext()) {
        QString path = files.next();
        ++scanned;
        if (files.fileName().contains(keyword, Qt::CaseInsensitive))
            matches.append(path);

        // 批量发送，避免每找到一个文件就刷新一次表格。
        if (matches.size() >= 100 || clock.elapsed() - lastUpdate >= 100) {
            lastUpdate = clock.elapsed();
            emit batch(matches, scanned, lastUpdate);
            matches.clear();
        }
    }
    emit batch(matches, scanned, clock.elapsed());
    emit done(stopped.load());
}
