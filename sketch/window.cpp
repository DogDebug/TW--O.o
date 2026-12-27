#include "window.h"
#include "canvas.h"
#include <QtWidgets>

Window::Window() : canvas(new Canvas(this))
{
    resize(1000, 650);
    setStyleSheet(R"(
        QMainWindow, QToolBar, QStatusBar, #panel { background: white; }
        QWidget { color:#233650; font-size:14px; }
        QToolBar { padding:10px; spacing:8px; border-bottom:1px solid #dbe2ef; }
        QToolButton, QPushButton { padding:8px; border:1px solid #dbe2ef;
                                   border-radius:7px; background:#fff; }
        QToolButton:hover, QPushButton:hover { background:#f1f5fe; }
        QToolButton:disabled { color:#98a6bc; }
        QPushButton:checked { background:#e9f0ff; color:#1d50cb; border-color:#2355da; }
        QLabel#brand { font-size:19px; font-weight:700; padding:0 16px 0 6px; }
        QLabel#title { font-weight: bold; }
        QPushButton#clear { color:#b43c32; }
        QStatusBar { padding:4px 12px; border-top:1px solid #dbe2ef; }
        QStatusBar::item { border:none; }
        QSlider::groove:horizontal { height:5px; background:#e4eaf3; border-radius:2px; }
        QSlider::sub-page:horizontal { background:#2355da; }
        QSlider::handle:horizontal { width:15px; margin:-5px 0; border-radius:7px; background:#2355da; }
    )");
    auto bar = addToolBar("画板");
    bar->setMovable(false);
    bar->setContextMenuPolicy(Qt::PreventContextMenu);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    bar->setIconSize({18,18});
    auto brand = new QLabel("点墨  /  涂鸦板", bar);
    brand->setObjectName("brand");
    bar->addWidget(brand);
    auto action = [bar](QString icon, QString name, QKeySequence key, auto callback) {
        auto a = bar->addAction(QIcon(":/icons/" + icon + ".svg"), name);
        a->setShortcut(key);
        a->setToolTip(name + "  " + key.toString(QKeySequence::NativeText));
        connect(a, &QAction::triggered, bar, callback);
        return a;
    };
    action("open", "打开", QKeySequence::Open, [this]{ open(); });
    action("save", "保存 PNG", QKeySequence::Save, [this]{ save(); });
    bar->addSeparator();
    auto undo = action("undo", "撤销", QKeySequence::Undo, [this]{ canvas->undo(); });
    auto redo = action("redo", "重做", QKeySequence::Redo, [this]{ canvas->redo(); });
    redo->setShortcuts({QKeySequence("Ctrl+Shift+Z"), QKeySequence("Ctrl+Y")});
    undo->setEnabled(false);
    redo->setEnabled(false);
    connect(canvas, &Canvas::historyChanged, this, [this,undo,redo](bool back, bool forward){
        undo->setEnabled(back);
        redo->setEnabled(forward);
        updateTitle();
    });

    auto central = new QWidget(this);
    auto row = new QHBoxLayout(central);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(0);
    row->addWidget(canvas, 1);
    auto panel = new QFrame(central);
    panel->setObjectName("panel");
    panel->setFixedWidth(220);
    row->addWidget(panel);
    setCentralWidget(central);
    auto controls = new QVBoxLayout(panel);
    controls->setContentsMargins(20,22,20,20);
    controls->setSpacing(14);
    auto title = [controls](QString text){
        auto l = new QLabel(text);
        l->setObjectName("title");
        controls->addWidget(l);
    };
    title("绘图工具");
    auto tools = new QHBoxLayout;
    auto pen = new QPushButton("画笔");
    auto rubber = new QPushButton("橡皮");
    auto group = new QButtonGroup(panel);
    for (auto button : {pen,rubber}) {
        button->setCheckable(true);
        tools->addWidget(button);
        group->addButton(button);
    }
    pen->setChecked(true);
    controls->addLayout(tools);
    controls->addSpacing(10);
    title("颜色");
    auto palette = new QGridLayout;
    palette->setSpacing(10);
    controls->addLayout(palette);
    auto choose = new QPushButton;
    controls->addWidget(choose);
    auto size = new QLabel;
    controls->addSpacing(10);
    controls->addWidget(size);
    auto width = new QSlider(Qt::Horizontal);
    width->setRange(1,80);
    width->setValue(12);
    controls->addWidget(width);
    controls->addStretch();
    auto clear = new QPushButton("清空画布");
    clear->setObjectName("clear");
    controls->addWidget(clear);

    auto state = new QLabel;
    auto coords = new QLabel;
    coords->setMinimumWidth(160);
    coords->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar()->addWidget(state,1);
    statusBar()->addPermanentWidget(coords);
    connect(canvas, &Canvas::positionChanged, coords, [coords](QPoint pos){
        coords->setText(pos.x()<0 ? "" : QString("X  %1     Y  %2").arg(pos.x()).arg(pos.y()));
    });
    auto refresh = [this, state, rubber, width, size, choose]{
        size->setText(QString("粗细                  %1 px").arg(width->value()));
        state->setText(QString("%1    /    %2 px    /    %3 × %4")
            .arg(rubber->isChecked() ? "橡皮" : "画笔  " + choose->property("ink").toString())
            .arg(width->value()).arg(canvas->image().width()).arg(canvas->image().height()));
    };
    connect(canvas, &Canvas::historyChanged, this, refresh);
    connect(rubber, &QPushButton::toggled, canvas, &Canvas::setEraser);
    connect(rubber, &QPushButton::toggled, this, refresh);
    connect(width, &QSlider::valueChanged, canvas, &Canvas::setWidth);
    connect(width, &QSlider::valueChanged, this, refresh);
    connect(clear, &QPushButton::clicked, canvas, &Canvas::clear);
    clear->setShortcut(QKeySequence("Ctrl+Delete"));
    clear->setToolTip("清空画布  Ctrl+Delete");
    auto setInk = [this, choose, pen, refresh](QColor c){
        if (!c.isValid()) return;
        canvas->setInk(c);
        pen->setChecked(true);
        choose->setProperty("ink", c.name().toUpper());
        choose->setText("自定义  " + c.name().toUpper());
        choose->setStyleSheet("QPushButton { border-left: 10px solid " + c.name() + "; }");
        refresh();
    };
    const QStringList colors{"#2355da","#15adac","#29965d","#182839",
                             "#884cc9","#ec5279","#ed7839","#f6bc35"};
    for (int i=0; i<colors.size(); ++i) {
        auto b = new QPushButton;
        b->setFixedSize(35,35);
        b->setStyleSheet("QPushButton{background:"+colors[i]+";border:none;border-radius:17px;}"
                         "QPushButton:hover{border:3px solid #ced9eb;}");
        const auto key = QString::number(i+1);
        b->setShortcut(QKeySequence(key));
        b->setToolTip(colors[i] + "   快捷键 " + key);
        b->setAccessibleName(b->toolTip());
        palette->addWidget(b,i/4,i%4);
        connect(b,&QPushButton::clicked,this,[setInk,c=colors[i]]{ setInk(QColor(c)); });
    }
    connect(choose,&QPushButton::clicked,this,[this,choose,setInk]{
        setInk(QColorDialog::getColor(QColor(choose->property("ink").toString()), this, "选择画笔颜色"));
    });
    setInk(QColor(colors.first()));
    updateTitle();
}

void Window::updateTitle()
{
    const auto name = fileName.isEmpty() ? "未命名" : QFileInfo(fileName).fileName();
    setWindowTitle(name + "[*] — 点墨");
    setWindowModified(canvas->modified());
}
bool Window::save()
{
    QFileDialog dialog(this, "保存图片", fileName, "PNG (*.png)");
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("png");
    if (!dialog.exec()) return false;
    auto path = dialog.selectedFiles().first();
    if (!path.endsWith(".png", Qt::CaseInsensitive) || !canvas->save(path)) {
        QMessageBox::warning(this,"保存失败","请检查 .png 扩展名、文件权限和磁盘空间。");
        return false;
    }
    fileName = path;
    updateTitle();
    return true;
}
bool Window::mayDiscard()
{
    if (!canvas->modified()) return true;
    auto answer = QMessageBox::question(this, "点墨", "要保存当前画布的修改吗？",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    return answer == QMessageBox::Discard || (answer == QMessageBox::Save && save());
}
void Window::open()
{
    auto path = QFileDialog::getOpenFileName(this, "打开图片", {}, "PNG (*.png *.PNG)");
    if (path.isEmpty() || !mayDiscard()) return;
    if (!canvas->load(path)) {
        QMessageBox::warning(this,"打开失败","请选择有效的 PNG 图片，最多 1600 万像素。");
        return;
    }
    fileName = path;
    updateTitle();
}
void Window::closeEvent(QCloseEvent *event)
{
    if (mayDiscard()) event->accept();
    else event->ignore();
}
