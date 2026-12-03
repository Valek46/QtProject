#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QSaveFile>

#include <memory>

class QNetworkReply;
class QUrl;

class Downloader : public QObject
{
    Q_OBJECT

public:
    explicit Downloader(QObject *parent = nullptr);

    bool isActive() const;
    void start(const QUrl &url, const QString &path);
    void cancel();

signals:
    void progress(qint64 received, qint64 total);
    void succeeded(const QString &path);
    void failed(const QString &message);
    void canceled();

private:
    bool writeAvailable();
    void finish();
    void fail(const QString &message);
    void clearTransfer();

    QNetworkAccessManager m_manager;
    QNetworkReply *m_reply = nullptr;
    std::unique_ptr<QSaveFile> m_output;
    qint64 m_bytesWritten = 0;
};
