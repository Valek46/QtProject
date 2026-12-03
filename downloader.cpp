#include "downloader.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QVariant>

#include <utility>

Downloader::Downloader(QObject *parent)
    : QObject(parent)
{
}

bool Downloader::isActive() const
{
    return m_reply != nullptr;
}

void Downloader::start(const QUrl &url, const QString &path)
{
    if (isActive())
        return;

    auto output = std::make_unique<QSaveFile>(path);
    output->setDirectWriteFallback(false);
    if (!output->open(QIODevice::WriteOnly)) {
        emit failed(output->errorString());
        return;
    }

    m_output = std::move(output);
    m_bytesWritten = 0;
    m_reply = m_manager.get(QNetworkRequest(url));
    connect(m_reply, &QIODevice::readyRead, this, [this] {
        if (!writeAvailable()) {
            fail(m_output->errorString());
            return;
        }
        bool hasLength = false;
        const auto total = m_reply->header(QNetworkRequest::ContentLengthHeader).toLongLong(&hasLength);
        emit progress(m_bytesWritten, hasLength ? total : -1);
    });
    connect(m_reply, &QNetworkReply::finished, this, &Downloader::finish);
}

void Downloader::cancel()
{
    if (isActive()) {
        clearTransfer();
        emit canceled();
    }
}

bool Downloader::writeAvailable()
{
    const QByteArray data = m_reply->readAll();
    if (!data.isEmpty() && m_output->write(data) != data.size())
        return false;
    m_bytesWritten += data.size();
    return true;
}

void Downloader::finish()
{
    if (m_reply->error() != QNetworkReply::NoError) {
        fail(m_reply->errorString());
        return;
    }

    // Drain any bytes delivered together with the finished signal.
    if (!writeAvailable() || !m_output->commit()) {
        fail(m_output->errorString());
        return;
    }

    const QString path = m_output->fileName();
    clearTransfer();
    emit succeeded(path);
}

void Downloader::fail(const QString &message)
{
    clearTransfer();
    emit failed(message);
}

void Downloader::clearTransfer()
{
    auto *reply = std::exchange(m_reply, nullptr);
    disconnect(reply, nullptr, this, nullptr);
    if (!reply->isFinished())
        reply->abort();
    reply->deleteLater();
    m_output.reset();
}
