#pragma once

#include <QMainWindow>

#include "downloader.h"

class QPushButton;
class QLabel;
class QLineEdit;
class QProgressBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QLineEdit    *m_urlEdit;
    QPushButton  *m_downloadButton;
    QPushButton  *m_cancelButton;
    QProgressBar *m_progress;
    QLabel       *m_statusLabel;

    Downloader m_downloader;

    void resetDownloadControls();

private slots:
    void onDownloadClicked();
    void onDownloadProgress(qint64 received, qint64 total);
};
