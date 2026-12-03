#include "downloader.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

namespace {

class HttpTestServer : public QObject
{
public:
    HttpTestServer()
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this] {
            m_socket = m_server.nextPendingConnection();
            connect(m_socket, &QTcpSocket::readyRead, this, [this] {
                m_request += m_socket->readAll();
            });
        });
    }

    bool listen()
    {
        return m_server.listen(QHostAddress::LocalHost);
    }

    QUrl url() const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1/file").arg(m_server.serverPort()));
    }

    bool hasRequest() const
    {
        return m_request.contains("\r\n\r\n");
    }

    void startResponse(qsizetype size, const QByteArray &fragment)
    {
        m_socket->write("HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: "
                        + QByteArray::number(size) + "\r\n\r\n" + fragment);
    }

    void finishResponse(const QByteArray &remaining)
    {
        m_socket->write(remaining);
        m_socket->disconnectFromHost();
    }

    void disconnectEarly()
    {
        m_socket->abort();
    }

private:
    QTcpServer m_server;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_request;
};

const QByteArray initialContents("previous complete file");
const QByteArray fragment = QByteArray::fromHex("00017f80");

bool createFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(initialContents) == initialContents.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

class DownloaderTest : public QObject
{
    Q_OBJECT

private slots:
    void savesAfterCompleteDownload();
    void preservesDestinationOnCancellation_data();
    void preservesDestinationOnCancellation();
    void preservesDestinationOnConnectionLoss_data();
    void preservesDestinationOnConnectionLoss();

private:
    void verifyInterruptedTransfer(bool existingFile, bool cancel);
};

void DownloaderTest::savesAfterCompleteDownload()
{
    HttpTestServer server;
    QVERIFY(server.listen());
    QTemporaryDir output;
    QVERIFY(output.isValid());
    const QString path = output.filePath("file.bin");
    QVERIFY(createFile(path));

    Downloader downloader;
    QSignalSpy progress(&downloader, &Downloader::progress);
    QSignalSpy succeeded(&downloader, &Downloader::succeeded);
    QSignalSpy failed(&downloader, &Downloader::failed);
    const QByteArray remaining = QByteArray::fromHex("feffff00");

    downloader.start(server.url(), path);
    QTRY_VERIFY(server.hasRequest());
    server.startResponse(fragment.size() + remaining.size(), fragment);
    QTRY_VERIFY(!progress.isEmpty() && progress.last().at(0).toLongLong() >= fragment.size());
    QCOMPARE(readFile(path), initialContents);

    server.finishResponse(remaining);
    QTRY_COMPARE(succeeded.count(), 1);
    QCOMPARE(succeeded.first().at(0).toString(), path);
    QVERIFY(failed.isEmpty());
    QVERIFY(!downloader.isActive());
    QCOMPARE(readFile(path), fragment + remaining);
}

void DownloaderTest::preservesDestinationOnCancellation_data()
{
    QTest::addColumn<bool>("existingFile");
    QTest::newRow("new file") << false;
    QTest::newRow("existing file") << true;
}

void DownloaderTest::preservesDestinationOnCancellation()
{
    QFETCH(bool, existingFile);
    verifyInterruptedTransfer(existingFile, true);
}

void DownloaderTest::preservesDestinationOnConnectionLoss_data()
{
    preservesDestinationOnCancellation_data();
}

void DownloaderTest::preservesDestinationOnConnectionLoss()
{
    QFETCH(bool, existingFile);
    verifyInterruptedTransfer(existingFile, false);
}

void DownloaderTest::verifyInterruptedTransfer(bool existingFile, bool cancel)
{
    HttpTestServer server;
    QVERIFY(server.listen());
    QTemporaryDir output;
    QVERIFY(output.isValid());
    const QString path = output.filePath("file.bin");
    if (existingFile)
        QVERIFY(createFile(path));

    Downloader downloader;
    QSignalSpy progress(&downloader, &Downloader::progress);
    QSignalSpy succeeded(&downloader, &Downloader::succeeded);
    QSignalSpy failed(&downloader, &Downloader::failed);
    QSignalSpy canceled(&downloader, &Downloader::canceled);

    downloader.start(server.url(), path);
    QTRY_VERIFY(server.hasRequest());
    server.startResponse(fragment.size() * 2, fragment);
    QTRY_VERIFY(!progress.isEmpty() && progress.last().at(0).toLongLong() >= fragment.size());

    if (cancel) {
        downloader.cancel();
        QTRY_COMPARE(canceled.count(), 1);
        QVERIFY(failed.isEmpty());
    } else {
        server.disconnectEarly();
        QTRY_COMPARE(failed.count(), 1);
        QVERIFY(canceled.isEmpty());
    }

    QVERIFY(succeeded.isEmpty());
    QVERIFY(!downloader.isActive());
    const auto files = QDir(output.path()).entryList(QDir::Files | QDir::Hidden);
    if (existingFile) {
        QCOMPARE(files, QStringList{"file.bin"});
        QCOMPARE(readFile(path), initialContents);
    } else {
        QVERIFY(files.isEmpty());
    }
}

QTEST_GUILESS_MAIN(DownloaderTest)

#include "downloader_test.moc"
