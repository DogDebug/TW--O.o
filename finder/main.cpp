#include "scanner.h"
#include "results.h"
#include <QtWidgets>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QWidget window;
    window.setWindowTitle("文件搜索器");
    window.resize(840, 530);
    window.setStyleSheet(R"(
        QWidget { background:#f4f7fb; color:#203651; font-size:14px; }
        QLabel#title { font-size:20px; font-weight:bold; }
        QLineEdit,QPushButton,QTableView { background:white; border:1px solid #d7e0ec; border-radius:6px; }
        QLineEdit,QPushButton { padding:8px 14px; }
        QPushButton:hover { border-color:#2573b6; }
        QPushButton#start:enabled { color:white; background:#2161b2; }
        QPushButton:disabled { color:#8a9ab1; }
        QTableView { alternate-background-color:#f7faff; selection-background-color:#dceaff; selection-color:#153557; }
        QHeaderView::section { background:#e5edf7; padding:8px; border:none; font-weight:bold; }
    )");
    auto layout = new QVBoxLayout(&window);
    layout->setContentsMargins(20,18,20,16);
    layout->setSpacing(12);
    auto title = new QLabel("文件搜索");
    title->setObjectName("title");
    layout->addWidget(title);
    auto pathBar = new QHBoxLayout;
    auto folder = new QLineEdit;
    folder->setObjectName("folder");
    folder->setPlaceholderText("请选择要搜索的文件夹");
    auto browse = new QPushButton("选择目录");
    pathBar->addWidget(folder,1);
    pathBar->addWidget(browse);
    layout->addLayout(pathBar);
    auto tools = new QHBoxLayout;
    auto keyword = new QLineEdit;
    keyword->setObjectName("keyword");
    keyword->setPlaceholderText("输入文件名关键词，例如 .cpp");
    keyword->setClearButtonEnabled(true);
    auto start = new QPushButton("开始搜索");
    start->setObjectName("start");
    auto cancel = new QPushButton("取消");
    cancel->setEnabled(false);
    tools->addWidget(keyword,1);
    tools->addWidget(start);
    tools->addWidget(cancel);
    layout->addLayout(tools);
    auto table = new QTableView;
    auto results = new Results(table);
    table->setModel(results);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(34);
    table->setColumnWidth(0,240);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(table,1);
    auto status = new QLabel("双击结果打开所在文件夹");
    layout->addWidget(status);

    QThread thread;
    auto scanner = new Scanner;
    scanner->moveToThread(&thread);
    QObject::connect(&thread,&QThread::finished,scanner,&QObject::deleteLater);
    thread.start();
    auto setBusy = [=](bool busy) {
        for (QWidget *w : QList<QWidget *>{start,folder,browse,keyword})
            w->setEnabled(!busy);
        cancel->setEnabled(busy);
    };
    QObject::connect(browse,&QPushButton::clicked,&window,[&window,folder] {
        QString dir = QFileDialog::getExistingDirectory(&window,"选择目录",folder->text());
        if (!dir.isEmpty()) folder->setText(dir);
    });
    QObject::connect(keyword,&QLineEdit::returnPressed,start,&QPushButton::click);
    QObject::connect(start,&QPushButton::clicked,&window,[=] {
        QFileInfo root(folder->text());
        QString word = keyword->text().trimmed();
        if (!root.isDir() || !root.isReadable() || word.isEmpty()) {
            status->setText("请填写可读取的目录和文件名关键词");
            return;
        }
        scanner->prepare();
        setBusy(true);
        results->clear();
        status->setText("正在搜索…");
        QMetaObject::invokeMethod(scanner,[scanner,root,word]{
            scanner->scan(root.filePath(),word);
        },Qt::QueuedConnection);
    });
    QObject::connect(scanner,&Scanner::batch,&window,[=](const QStringList &paths,int scanned,qint64 ms){
        results->append(paths);
        status->setText(QString("扫描 %1 个文件     匹配 %2 个     耗时 %3 ms")
                        .arg(scanned).arg(results->rowCount()).arg(ms));
    });
    QObject::connect(scanner,&Scanner::done,&window,[=](bool cancelled){
        setBusy(false);
        status->setText((cancelled ? "已取消     " : "已完成     ") + status->text());
    });
    QObject::connect(cancel,&QPushButton::clicked,&window,[=]{
        scanner->cancel();
        cancel->setEnabled(false);
    });
    QObject::connect(table,&QTableView::doubleClicked,&window,[=](const QModelIndex &index){
        auto path = results->index(index.row(),1).data().toString();
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()))) status->setText("无法打开目录");
    });
    window.show();
    int result = app.exec();
    scanner->cancel();
    thread.quit();
    thread.wait();
    return result;
}
