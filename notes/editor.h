#pragma once
#include "notebook.h"
#include <QWidget>
#include <QTimer>
class QListView;
class QLineEdit;
class QPlainTextEdit;
class QTextBrowser;
class QLabel;
class QSortFilterProxyModel;
class QPushButton;
class QStackedWidget;
class Editor : public QWidget
{
    Q_OBJECT
  public:
    explicit Editor(const QString &path);

  protected:
    void closeEvent(QCloseEvent *event) override;

  private:
    Notebook *book;
    QSortFilterProxyModel *proxy;
    QListView *list;
    QLineEdit *search, *title, *tags;
    QPlainTextEdit *body;
    QTextBrowser *preview;
    QStackedWidget *pages;
    QPushButton *mode, *remove;
    QLabel *summary, *status, *count;
    QString file;
    QTimer autosave;
    int current = -1;
    bool dirty = false;
    void selectNote(const QModelIndex &index);
    void edit();
    void addNote();
    void deleteNote();
    bool flush();
    void transfer(bool importing);
    void updateCount();
};
