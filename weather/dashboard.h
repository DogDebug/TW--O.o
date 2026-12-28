#pragma once
#include "forecast.h"
#include <QWidget>
#include <QNetworkAccessManager>
#include <QTimer>
class QLabel;
class QPushButton;
class Dashboard : public QWidget
{
    Q_OBJECT
  public:
    explicit Dashboard(QUrl endpoint = Forecast::url());
  public slots:
    void refresh();

  private:
    Forecast *model;
    QLabel *status;
    QPushButton *reload, *demo;
    QNetworkAccessManager network;
    QTimer interval;
    QNetworkReply *active = nullptr;
    QUrl endpoint;
    QString cache;
    void loadCache();
    void showError(const QString &reason);
};
