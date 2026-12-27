#include "game.h"
#include "board.h"
#include <QtWidgets>

static QString formatTime(int seconds)
{
    return QString("%1:%2").arg(seconds/60,2,10,QChar('0')).arg(seconds%60,2,10,QChar('0'));
}

Game::Game()
{
    setWindowTitle("星轨 · 记忆翻牌");
    resize(720,750);
    setStyleSheet(R"(
        QMainWindow, #shell, QStatusBar { background:#141e35; }
        QLabel { color:#f5f8ff; font-size:15px; }
        #name { font-size:25px; font-weight:bold; }
        #stats { background:#1e2d4d; border-radius:14px; }
        #number { color:#95ecdb; font-size:22px; font-weight:bold; }
        #label, QStatusBar { color:#bfd0eb; font-size:14px; }
        QPushButton { padding:9px 15px; border-radius:8px; background:#253658;
                      color:#d4dff5; font-size:14px; }
        QPushButton:hover { background:#394f78; }
        QPushButton:checked { background:#48649c; color:#ffffff; }
        QPushButton#again { background:#95ecdb; color:#162743; font-weight:bold; }
        QPushButton#again:hover { background:#b9fff1; }
        QStatusBar { padding:0px 20px 10px; }
        QStatusBar::item { border:none; }
    )");
    auto shell = new QWidget(this);
    shell->setObjectName("shell");
    setCentralWidget(shell);
    auto column = new QVBoxLayout(shell);
    column->setContentsMargins(26,22,26,12);
    column->setSpacing(16);
    auto header = new QHBoxLayout;
    auto name = new QLabel("星轨  /  记忆翻牌");
    name->setObjectName("name");
    header->addWidget(name);
    header->addStretch();
    auto levels = new QButtonGroup(this);
    for (auto text : {"入门","标准","挑战"}) {
        auto button = new QPushButton(text);
        button->setCheckable(true);
        levels->addButton(button,levels->buttons().size());
        header->addWidget(button);
    }
    levels->button(1)->setChecked(true);
    auto again = new QPushButton("重新开始");
    again->setObjectName("again");
    again->setShortcut(QKeySequence("Ctrl+R"));
    again->setToolTip("重新洗牌  Ctrl+R");
    header->addSpacing(8);
    header->addWidget(again);
    column->addLayout(header);

    auto panel = new QFrame;
    panel->setObjectName("stats");
    auto stats = new QHBoxLayout(panel);
    stats->setContentsMargins(16,12,16,12);
    auto stat = [stats](QString title){
        auto label = new QLabel(title);
        label->setObjectName("label");
        auto value = new QLabel;
        value->setObjectName("number");
        stats->addWidget(label);
        stats->addWidget(value);
        return value;
    };
    auto pairs = stat("配对");
    stats->addStretch();
    auto steps = stat("步数");
    stats->addStretch();
    auto time = stat("用时");
    column->addWidget(panel);
    auto board = new Board;
    column->addWidget(board,1);
    auto hint = new QLabel;
    hint->setObjectName("label");
    statusBar()->addWidget(hint,1);
    auto best = new QLabel;
    best->setObjectName("label");
    statusBar()->addPermanentWidget(best);

    auto settings = new QSettings("QtPractice","StarPairs",this);
    auto key = [levels]{ return QString("best/%1").arg(levels->checkedId()); };
    auto showBest = [best,settings,key]{
        int record = settings->value(key(),0).toInt();
        best->setText(record ? QString("最少步数   %1").arg(record) : "最少步数   —");
    };
    connect(board,&Board::hintChanged,hint,&QLabel::setText);
    connect(board,&Board::statusChanged,this,[pairs,steps,time](int moves,int found,int total,int sec){
        pairs->setText(QString("%1 / %2").arg(found).arg(total));
        steps->setText(QString::number(moves));
        time->setText(formatTime(sec));
    });
    auto start = [levels,board,showBest]{
        board->restart(levels->checkedId());
        showBest();
    };
    connect(again,&QPushButton::clicked,this,start);
    connect(levels,&QButtonGroup::idClicked,this,start);
    connect(board,&Board::won,this,[this,settings,key,showBest,start](int moves,int seconds){
        const int previous = settings->value(key(),0).toInt();
        bool record = !previous || moves < previous;
        if (record) {
            settings->setValue(key(),moves);
            showBest();
        }
        QMessageBox box(QMessageBox::Information, "星轨",
                        QString("%1\n共走 %2 步，用时 %3。")
                        .arg(record ? "刷新了本档纪录！" : "全部配对完成！")
                        .arg(moves).arg(formatTime(seconds)),QMessageBox::NoButton,this);
        box.setStyleSheet("QMessageBox{background:#141e35;}");
        auto play = box.addButton("再来一局", QMessageBox::AcceptRole);
        box.addButton("查看棋盘", QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() == play) QTimer::singleShot(0,this,start);
    });
    start();
}
