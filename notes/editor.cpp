#include "editor.h"
#include "highlighter.h"
#include <QtWidgets>

namespace
{
class NoteTile : public QStyledItemDelegate
{
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return {230, 86};
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &index) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        auto rect = o.rect.adjusted(0, 3, -2, -3);
        bool active = o.state & QStyle::State_Selected;
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(active                              ? "#dce6ff"
                           : o.state & QStyle::State_MouseOver ? "#e9eef7"
                                                               : "#f4f6fb"));
        p->drawRoundedRect(rect, 10, 10);
        p->translate(rect.topLeft());
        auto font = o.font;
        font.setPixelSize(15);
        font.setBold(true);
        p->setFont(font);
        p->setPen(QColor(active ? "#244798" : "#1b304a"));
        auto name = index.data().toString().trimmed();
        p->drawText(14, 29,
                    p->fontMetrics().elidedText(name.isEmpty() ? "无标题" : name, Qt::ElideRight,
                                                rect.width() - 26));
        font.setPixelSize(12);
        font.setBold(false);
        p->setFont(font);
        auto tags = index.data(Notebook::Tags).toString().trimmed();
        QColor dot = tags.isEmpty() ? QColor("#93a0b9")
                                    : QColor::fromHsv((tags.front().unicode() * 67) % 360, 155, 188);
        p->setPen(Qt::NoPen);
        p->setBrush(dot);
        p->drawEllipse(QPoint(19, 55), 4, 4);
        p->setPen(QColor("#526382"));
        p->drawText(31, 60,
                    p->fontMetrics().elidedText(tags.isEmpty() ? "未分类" : tags, Qt::ElideRight,
                                                rect.width() - 133));
        p->drawText(rect.width() - 88, 60,
                    index.data(Notebook::Updated).toDateTime().toString("MM-dd HH:mm"));
        p->restore();
    }
};

// 预览仅渲染文本，不自动读取 Markdown 引用的外部图片。
class LocalPreview : public QTextBrowser
{
  protected:
    QVariant loadResource(int, const QUrl &) override
    {
        return {};
    }
};
} // namespace

Editor::Editor(const QString &path) : file(path)
{
    resize(1030, 660);
    setMinimumSize(780, 480);
    setWindowTitle("拾页 · Markdown 笔记");
    setStyleSheet(R"(
        QWidget {background:white;color:#20304a;font-size:14px;}
        #side,#side QLabel,#side QListView {background:#f4f6fb;}
        #brand {font-size:22px;font-weight:bold;}
        #count,#status,#summary,#type {font-size:13px;color:#5b6d87;}
        #status[error="true"] {color:#b22c37;}
        QPushButton {padding:8px 13px;border:1px solid #dce1ed;border-radius:8px;}
        QPushButton:hover {background:#eaf0ff;color:#274da9;}
        QPushButton:disabled {color:#8f9db3;}
        #new,#mode:checked {background:#365bc1;color:white;font-weight:bold;border-color:#365bc1;}
        #new:hover {background:#2449ab;}
        #remove:enabled {color:#ab3c43;}
        QLineEdit {padding:9px;border:1px solid #dce1ed;border-radius:8px;}
        QLineEdit:focus {border-color:#7491d6;}
        #title {font-size:25px;font-weight:bold;padding:6px 0;border:none;}
        #tags {color:#4668a7;border:none;padding:4px 0;}
        QPlainTextEdit,QTextBrowser {border:none;font-size:16px;selection-background-color:#bfd1ff;selection-color:#173254;}
        QListView {border:none;outline:none;}
        #line {background:#e1e6ef;}
    )");
    book = new Notebook(this);
    proxy = new QSortFilterProxyModel(this);
    proxy->setSourceModel(book);
    proxy->setFilterRole(Notebook::Search);
    proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    // 编辑时冻结过滤结果，避免输入一半因关键词变化而切到其他笔记。
    proxy->setDynamicSortFilter(false);
    auto row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    auto side = new QWidget;
    side->setObjectName("side");
    side->setFixedWidth(300);
    row->addWidget(side);
    auto left = new QVBoxLayout(side);
    left->setContentsMargins(17, 21, 14, 16);
    left->setSpacing(12);
    auto brand = new QLabel("拾页   /   笔记库");
    brand->setObjectName("brand");
    auto add = new QPushButton("＋ 新建");
    add->setObjectName("new");
    add->setShortcut(QKeySequence::New);
    add->setToolTip("新建笔记  Ctrl+N");
    auto top = new QHBoxLayout;
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(add);
    left->addLayout(top);
    search = new QLineEdit;
    search->setObjectName("search");
    search->setPlaceholderText("搜索标题、标签或正文   Ctrl+F");
    search->setClearButtonEnabled(true);
    left->addWidget(search);
    list = new QListView;
    list->setModel(proxy);
    list->setItemDelegate(new NoteTile(list));
    list->setEditTriggers(QListView::NoEditTriggers);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    left->addWidget(list, 1);
    count = new QLabel;
    count->setObjectName("count");
    left->addWidget(count);
    auto files = new QHBoxLayout;
    auto in = new QPushButton("导入 JSON");
    auto out = new QPushButton("导出 JSON");
    files->addWidget(in);
    files->addWidget(out);
    left->addLayout(files);

    auto right = new QVBoxLayout;
    row->addLayout(right, 1);
    right->setContentsMargins(28, 21, 28, 16);
    right->setSpacing(12);
    auto actions = new QHBoxLayout;
    auto type = new QLabel("Markdown");
    type->setObjectName("type");
    actions->addWidget(type);
    actions->addStretch();
    mode = new QPushButton("预览");
    mode->setObjectName("mode");
    mode->setCheckable(true);
    mode->setShortcut(QKeySequence("Ctrl+E"));
    mode->setToolTip("切换编辑与预览  Ctrl+E");
    auto save = new QPushButton("保存");
    save->setShortcut(QKeySequence::Save);
    remove = new QPushButton("删除");
    remove->setObjectName("remove");
    for (auto b : {mode, save, remove})
        actions->addWidget(b);
    right->addLayout(actions);
    title = new QLineEdit;
    title->setObjectName("title");
    title->setPlaceholderText("笔记标题");
    tags = new QLineEdit;
    tags->setObjectName("tags");
    tags->setPlaceholderText("添加标签，用空格分隔");
    right->addWidget(title);
    right->addWidget(tags);
    auto line = new QFrame;
    line->setObjectName("line");
    line->setFixedHeight(1);
    right->addWidget(line);
    pages = new QStackedWidget;
    body = new QPlainTextEdit;
    body->setPlaceholderText("从这里开始记录…");
    new MarkdownHighlighter(body->document());
    preview = new LocalPreview;
    preview->setOpenLinks(false);
    preview->setOpenExternalLinks(false);
    preview->document()->setDefaultStyleSheet(
        "h1,h2,h3{color:#244793;} code{color:#a05023;} blockquote{color:#367c68;}");
    pages->addWidget(body);
    pages->addWidget(preview);
    auto empty = new QLabel("点击「＋ 新建」开始记录，或在左侧搜索已有笔记。");
    empty->setAlignment(Qt::AlignCenter);
    pages->addWidget(empty);
    right->addWidget(pages, 1);
    auto info = new QHBoxLayout;
    status = new QLabel;
    status->setObjectName("status");
    summary = new QLabel;
    summary->setObjectName("summary");
    info->addWidget(status);
    info->addStretch();
    info->addWidget(summary);
    right->addLayout(info);

    autosave.setSingleShot(true);
    autosave.setInterval(600);
    connect(&autosave, &QTimer::timeout, this, &Editor::flush);
    connect(add, &QPushButton::clicked, this, &Editor::addNote);
    connect(remove, &QPushButton::clicked, this, &Editor::deleteNote);
    connect(save, &QPushButton::clicked, this, &Editor::flush);
    connect(in, &QPushButton::clicked, this, [this] { transfer(true); });
    connect(out, &QPushButton::clicked, this, [this] { transfer(false); });
    auto find = new QShortcut(QKeySequence::Find, this);
    connect(find, &QShortcut::activated, this, [this] {
        search->setFocus();
        search->selectAll();
    });
    connect(mode, &QPushButton::toggled, this, [this](bool on) {
        if (on)
        {
            auto doc = preview->document();
            doc->setMarkdown(body->toPlainText(),
                             QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) |
                                 QTextDocument::MarkdownNoHTML);
            for (auto block = doc->begin(); block.isValid(); block = block.next())
            {
                QTextCursor cursor(block);
                auto format = block.blockFormat();
                int heading = format.headingLevel();
                format.setTopMargin(heading && block.blockNumber() > 0 ? 14 : 2);
                format.setBottomMargin(heading ? 6 : 2);
                format.setLineHeight(112, QTextBlockFormat::ProportionalHeight);
                if (format.hasProperty(QTextFormat::BlockCodeLanguage) || format.nonBreakableLines())
                {
                    format.setBackground(QColor("#eef3fc"));
                    format.setLeftMargin(12);
                }
                cursor.setBlockFormat(format);
            }
            preview->moveCursor(QTextCursor::Start);
        }
        pages->setCurrentIndex(on ? 1 : 0);
        mode->setText(on ? "编辑" : "预览");
    });
    connect(search, &QLineEdit::textChanged, this, [this](const QString &query) {
        QSignalBlocker guard(list->selectionModel());
        proxy->setFilterFixedString(query.trimmed());
        auto i = proxy->mapFromSource(book->index(current));
        if (!i.isValid())
            i = proxy->index(0, 0);
        list->setCurrentIndex(i);
        selectNote(i);
        updateCount();
    });
    connect(list->selectionModel(), &QItemSelectionModel::currentChanged, this, &Editor::selectNote);
    connect(body, &QPlainTextEdit::textChanged, this, &Editor::edit);
    connect(title, &QLineEdit::textEdited, this, &Editor::edit);
    connect(tags, &QLineEdit::textEdited, this, &Editor::edit);
    QString error;
    if (QFile::exists(file) && book->importFile(file, error) < 0)
    {
        // 读取失败时锁住写操作，避免空库覆盖旧笔记。
        status->setText("读取失败，已停止写入");
        status->setToolTip(error + "\n" + file);
        add->setEnabled(false);
        in->setEnabled(false);
        out->setEnabled(false);
        save->setEnabled(false);
    }
    selectNote({});
    if (book->rowCount())
        list->setCurrentIndex(proxy->index(0, 0));
    updateCount();
}

void Editor::updateCount()
{
    count->setText(QString("显示 %1 / %2 篇").arg(proxy->rowCount()).arg(book->rowCount()));
}

void Editor::selectNote(const QModelIndex &index)
{
    current = proxy->mapToSource(index).row();
    QSignalBlocker block(body);
    bool valid = current >= 0;
    title->setEnabled(valid);
    tags->setEnabled(valid);
    mode->setEnabled(valid);
    remove->setEnabled(valid);
    mode->setChecked(false);
    title->setText(index.data().toString());
    tags->setText(index.data(Notebook::Tags).toString());
    body->setPlainText(index.data(Notebook::Text).toString());
    pages->setCurrentIndex(valid ? 0 : 2);
    summary->setText(valid ? QString("%1 字符").arg(body->toPlainText().size()) : QString());
}

void Editor::edit()
{
    if (current < 0)
        return;
    auto text = body->toPlainText();
    book->update(current, title->text(), tags->text(), text);
    summary->setText(QString("%1 字符").arg(text.size()));
    dirty = true;
    status->setText("等待保存…");
    autosave.start();
}

void Editor::addNote()
{
    search->clear();
    QSignalBlocker guard(list->selectionModel());
    book->prepend({"", "", "", QDateTime::currentDateTime()});
    list->setCurrentIndex(proxy->index(0, 0));
    selectNote(proxy->index(0, 0));
    title->setFocus();
    updateCount();
    dirty = true;
    flush();
}

void Editor::deleteNote()
{
    if (current < 0 ||
        QMessageBox::question(this, "删除笔记", "确定删除当前笔记吗？删除后无法撤销。",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    QSignalBlocker guard(list->selectionModel());
    book->removeRow(current);
    proxy->setFilterFixedString(search->text().trimmed());
    auto next = proxy->index(0, 0);
    list->setCurrentIndex(next);
    selectNote(next);
    updateCount();
    dirty = true;
    flush();
}

bool Editor::flush()
{
    autosave.stop();
    if (!dirty)
        return true;
    QString error;
    bool ok = book->save(file, error);
    status->setProperty("error", !ok);
    status->style()->polish(status);
    status->setText(ok ? "已保存  ·  " + QTime::currentTime().toString("HH:mm:ss")
                       : "保存失败，请导出备份");
    status->setToolTip(ok ? file : error);
    dirty = !ok;
    return ok;
}

void Editor::transfer(bool importing)
{
    QString dir = QSettings().value("directory", QDir::homePath()).toString();
    QString path = importing ? QFileDialog::getOpenFileName(this, "合并笔记库", dir, "JSON (*.json)")
                             : QFileDialog::getSaveFileName(this, "导出全部笔记",
                                                            dir + "/notes-backup.json", "JSON (*.json)");
    if (path.isEmpty())
        return;
    if (!importing && !path.endsWith(".json", Qt::CaseInsensitive))
    {
        path += ".json";
        if (QFile::exists(path) && QMessageBox::question(this, "导出", "目标文件已存在，确定覆盖？",
                                                         QMessageBox::Yes | QMessageBox::No,
                                                         QMessageBox::No) != QMessageBox::Yes)
            return;
    }
    QSettings().setValue("directory", QFileInfo(path).absolutePath());
    QString error;
    if (importing)
    {
        int n = book->importFile(path, error);
        if (n < 0)
        {
            QMessageBox::warning(this, "导入失败", error);
            return;
        }
        if (n)
        {
            dirty = true;
            search->clear();
            list->setCurrentIndex(proxy->index(book->rowCount() - n, 0));
            updateCount();
            if (!flush())
                return;
        }
        QMessageBox::information(this, "合并完成", QString("新增 %1 篇，重复记录已跳过。").arg(n));
    }
    else if (!book->save(path, error))
        QMessageBox::warning(this, "导出失败", error);
    else
        QMessageBox::information(this, "导出成功", QString("已导出 %1 篇笔记。").arg(book->rowCount()));
}

void Editor::closeEvent(QCloseEvent *event)
{
    if (flush() ||
        QMessageBox::question(this, "保存失败", "有修改尚未写入磁盘。确定放弃修改并退出？",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
        event->accept();
    else
        event->ignore();
}
