#include "mainwindow.h"

#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QUrl>
#include <QFileInfo>
#include <QFileDialog>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_urlEdit(new QLineEdit(this)),
    m_downloadButton(new QPushButton("Скачать", this)),
    m_cancelButton(new QPushButton("Отмена", this)),
    m_progress(new QProgressBar(this)),
    m_statusLabel(new QLabel("Ожидание URL...", this))
{
    setWindowTitle("Простой загрузчик файлов");

    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_cancelButton->setEnabled(false);

    auto *urlLabel = new QLabel("Введите URL:", this);

    auto *urlLayout = new QHBoxLayout();
    urlLayout->addWidget(urlLabel);
    urlLayout->addWidget(m_urlEdit);

    auto *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addWidget(m_downloadButton);
    buttonsLayout->addWidget(m_cancelButton);

    auto *mainLayout = new QVBoxLayout();
    mainLayout->addLayout(urlLayout);
    mainLayout->addLayout(buttonsLayout);
    mainLayout->addWidget(m_progress);
    mainLayout->addWidget(m_statusLabel);

    auto *central = new QWidget(this);
    central->setLayout(mainLayout);
    setCentralWidget(central);

    connect(m_downloadButton, &QPushButton::clicked,
            this, &MainWindow::onDownloadClicked);

    connect(m_cancelButton, &QPushButton::clicked,
            &m_downloader, &Downloader::cancel);
    connect(&m_downloader, &Downloader::progress, this, &MainWindow::onDownloadProgress);
    connect(&m_downloader, &Downloader::succeeded, this, [this](const QString &path) {
        resetDownloadControls();
        m_statusLabel->setText("Загрузка завершена: " + path);
    });
    connect(&m_downloader, &Downloader::failed, this, [this](const QString &message) {
        resetDownloadControls();
        m_statusLabel->setText("Ошибка загрузки: " + message);
    });
    connect(&m_downloader, &Downloader::canceled, this, [this] {
        resetDownloadControls();
        m_statusLabel->setText("Загрузка отменена.");
    });
}

void MainWindow::onDownloadClicked()
{
    const QString urlText = m_urlEdit->text().trimmed();

    if (urlText.isEmpty()) {
        m_statusLabel->setText("Пожалуйста, введите URL.");
        return;
    }

    if (m_downloader.isActive()) {
        m_statusLabel->setText("Загрузка уже выполняется...");
        return;
    }

    QUrl url(urlText);
    if (!url.isValid()) {
        m_statusLabel->setText("Некорректный URL.");
        return;
    }

    QString suggestedName = QFileInfo(url.path()).fileName();
    if (suggestedName.isEmpty())
        suggestedName = "download.bin";

    QString savePath = QFileDialog::getSaveFileName(
        this,
        "Сохранить файл как...",
        suggestedName
        );

    if (savePath.isEmpty()) {
        m_statusLabel->setText("Сохранение отменено пользователем.");
        return;
    }

    m_statusLabel->setText("Подключаемся к: " + url.toString());
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_downloadButton->setEnabled(false);
    m_cancelButton->setEnabled(true);
    m_downloader.start(url, savePath);
}

void MainWindow::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal <= 0) {
        m_progress->setRange(0, 0);
        return;
    }

    m_progress->setRange(0, 100);
    int percent = static_cast<int>((bytesReceived * 100) / bytesTotal);
    m_progress->setValue(percent);

    m_statusLabel->setText(
        QString("Загружено %1 / %2 байт")
            .arg(bytesReceived)
            .arg(bytesTotal)
        );
}

void MainWindow::resetDownloadControls()
{
    m_downloadButton->setEnabled(true);
    m_cancelButton->setEnabled(false);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
}
