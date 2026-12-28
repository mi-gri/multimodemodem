// SPDX-License-Identifier: GPL-3.0-or-later
// Wavelog/Cloudlog API client against a local fake server.
#include "network/WavelogClient.h"
#include "network/WavelogPendingLog.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QTemporaryDir>

#include <QCoreApplication>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QPointer>
#include <QTcpSocket>
#include <QTimer>
#include <functional>
#include <iostream>
#include <stdexcept>

static void check(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }

struct Request { QByteArray method, path, body; };

// Minimal HTTP/1.1 server: one request per connection, scripted replies.
class FakeServer : public QObject
{
public:
    std::function<QPair<int, QByteArray>(const Request &)> handler;
    QVector<Request> requests;
    bool omitContentLength = false;   // body ends with the connection only
    int bodyChunks = 1;               // > 1: body delivered in pieces 20 ms apart
    QByteArray extraHeaders;          // e.g. "Location: ...\r\n" for a redirect
    FakeServer()
    {
        connect(&server, &QTcpServer::newConnection, this, [this]() {
            while (QTcpSocket *socket = server.nextPendingConnection()) {
                auto *buffer = new QByteArray;
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket, buffer]() {
                    buffer->append(socket->readAll());
                    const int headerEnd = buffer->indexOf("\r\n\r\n");
                    if (headerEnd < 0) return;
                    const QByteArray header = buffer->left(headerEnd);
                    int length = 0;
                    for (const QByteArray &line : header.split('\n'))
                        if (line.toLower().startsWith("content-length:")) length = line.mid(15).trimmed().toInt();
                    if (buffer->size() < headerEnd + 4 + length) return;
                    Request request;
                    const QList<QByteArray> first = header.split('\n').first().trimmed().split(' ');
                    request.method = first.value(0);
                    request.path = first.value(1);
                    request.body = buffer->mid(headerEnd + 4, length);
                    requests.append(request);
                    const auto reply = handler(request);
                    socket->write("HTTP/1.1 " + QByteArray::number(reply.first) + " X\r\nContent-Type: application/json\r\n" + extraHeaders +
                                  (omitContentLength ? QByteArray()
                                                     : "Content-Length: " + QByteArray::number(reply.second.size()) + "\r\n") +
                                  "Connection: close\r\n\r\n");
                    const int pieces = qMax(1, bodyChunks);
                    const int step = (reply.second.size() + pieces - 1) / pieces;
                    QPointer<QTcpSocket> guard(socket);
                    for (int i = 0; i < pieces; ++i) {
                        const QByteArray part = reply.second.mid(i * step, step);
                        QTimer::singleShot(20 * i, socket, [guard, part, last = i == pieces - 1]() {
                            if (!guard) return;
                            guard->write(part);
                            if (last) guard->disconnectFromHost();
                        });
                    }
                    delete buffer;
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
        server.listen(QHostAddress::LocalHost);
    }
    QString url() const { return QStringLiteral("http://127.0.0.1:%1/index.php/").arg(server.serverPort()); }
    QTcpServer server;
};

template <typename Signal>
static bool waitFor(WavelogClient *sender, Signal signal, int count = 1, int timeoutMs = 8000)
{
    int seen = 0;
    QEventLoop loop;
    auto connection = QObject::connect(sender, signal, &loop, [&]() { if (++seen >= count) loop.quit(); });
    QTimer::singleShot(timeoutMs, &loop, &QEventLoop::quit);
    if (seen < count) loop.exec();
    QObject::disconnect(connection);
    return seen >= count;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    // Pure helpers.
    check(WavelogClient::endpoint(" https://log.example.com/index.php/ ", "qso").toString() ==
          "https://log.example.com/index.php/api/qso", "endpoint with index.php");
    check(WavelogClient::endpoint("log.example.com", "radio").toString() == "https://log.example.com/api/radio",
          "endpoint defaults to https");
    check(WavelogClient::isInsecureUrl("http://log.example.com/index.php"), "public http refused");
    check(!WavelogClient::isSupportedUrl("file:///etc/passwd") && !WavelogClient::isSupportedUrl("ftp://log.example.com") &&
          WavelogClient::isSupportedUrl("https://log.example.com") && WavelogClient::isSupportedUrl("http://192.168.1.20") &&
          WavelogClient::isSupportedUrl("log.example.com"), "only http and https URLs are used (audit 19.12.)");
    check(WavelogClient::isInsecureUrl("http://93.184.216.34/index.php"), "public IP over http refused");
    check(!WavelogClient::isInsecureUrl("https://log.example.com/index.php") && !WavelogClient::isInsecureUrl("log.example.com"),
          "https allowed");
    check(!WavelogClient::isInsecureUrl("http://127.0.0.1:8086/index.php") && !WavelogClient::isInsecureUrl("http://localhost/") &&
          !WavelogClient::isInsecureUrl("http://192.168.1.20/wavelog") && !WavelogClient::isInsecureUrl("http://10.1.2.3") &&
          !WavelogClient::isInsecureUrl("http://wavelog/index.php") && !WavelogClient::isInsecureUrl("http://nas.local/wavelog") &&
          !WavelogClient::isInsecureUrl("http://[::1]:8080/") && !WavelogClient::isInsecureUrl("http://[fd12:3456::1]/") &&
          !WavelogClient::isInsecureUrl("http://[fe80::1]/"), "local http allowed");
    check(WavelogClient::isInsecureUrl("http://[2a00:1450:4001::200e]/index.php"), "public IPv6 over http refused");
    WavelogClient::Config config{"x", "KEY", "7"};
    {   // Plain http to a public host is refused unless explicitly allowed.
        WavelogClient guard;
        WavelogClient::Config publicHttp{"http://log.example.invalid/index.php", "KEY", "7"};
        QString refused;
        QObject::connect(&guard, &WavelogClient::stationsFetched, [&](bool, const QVector<WavelogClient::Station> &, const QString &e) { refused = e; });
        guard.fetchStations(publicHttp);
        check(refused.contains("unencrypted"), "public http refused without override");
        publicHttp.allowInsecureHttp = true; refused.clear();
        guard.fetchStations(publicHttp);
        waitFor(&guard, &WavelogClient::stationsFetched);
        check(!refused.contains("unencrypted"), "override sends over http");
    }
    const QJsonObject qso = QJsonDocument::fromJson(WavelogClient::qsoPayload(config, "<CALL:4>DL1X<EOR>\n")).object();
    check(qso.value("key").toString() == "KEY" && qso.value("station_profile_id").toString() == "7" &&
          qso.value("type").toString() == "adif" && qso.value("string").toString() == "<CALL:4>DL1X<EOR>", "qso payload");
    const QJsonObject radio = QJsonDocument::fromJson(WavelogClient::radioPayload("KEY", "MMM", 14074000, "ft8", 48.25)).object();
    check(radio.value("frequency").toVariant().toLongLong() == 14074000 && radio.value("mode").toString() == "FT8" &&
          radio.value("radio").toString() == "MMM" && qAbs(radio.value("power").toDouble() - 48.25) < 1e-9, "radio payload");
    check(!QJsonDocument::fromJson(WavelogClient::radioPayload("KEY", "MMM", 7074000, "", -1)).object().contains("power"),
          "radio payload without power");
    check(WavelogClient::parseQsoReply(201, R"({"status":"created","adif_count":1,"adif_errors":0,"messages":[]})", false, {}).ok,
          "wavelog created");
    check(WavelogClient::parseQsoReply(201, R"({"status":"created","imported_count":1,"messages":[]})", false, {}).ok,
          "cloudlog created");
    const auto dupe = WavelogClient::parseQsoReply(201, R"({"status":"created","adif_count":1,"adif_errors":1,"messages":["Duplicate for DL1X"]})", false, {});
    check(!dupe.ok && !dupe.retry && dupe.message.contains("Duplicate"), "rejected record reported");
    check(dupe.duplicate, "duplicate recognised as already in the online log");
    const auto key = WavelogClient::parseQsoReply(401, R"({"status":"failed","reason":"missing or wrong api key"})", true, "x");
    check(!key.ok && !key.retry && key.message.contains("api key"), "wrong key not retried");
    check(WavelogClient::parseQsoReply(0, {}, true, "Connection refused").retry, "network error retried");
    check(WavelogClient::parseQsoReply(503, "<html>", true, "x").retry, "server error retried");
    const auto html = WavelogClient::parseQsoReply(200, "<html>login</html>", false, {});
    check(!html.ok && !html.retry && html.message.contains("index.php"), "HTML reply hints at the URL");
    QString error;
    const auto stations = WavelogClient::parseStations(
        R"([{"station_id":"3","station_profile_name":"Home","station_callsign":"do3box","station_gridsquare":"jo31","station_active":"1"},
            {"station_id":4,"station_profile_name":"Portable","station_callsign":"DO3BOX/P","station_active":null}])", &error);
    check(stations.size() == 2 && stations[0].id == "3" && stations[0].callsign == "DO3BOX" && stations[0].active &&
          stations[1].id == "4" && !stations[1].active, "station list parsed");
    check(WavelogClient::parseStations(R"({"status":"failed","reason":"missing or invalid api key"})", &error).isEmpty() &&
          error.contains("invalid api key"), "station error reported");

    // Against the fake server.
    FakeServer server;
    check(server.server.isListening(), "fake server listening");
    config.url = server.url();
    WavelogClient client;
    client.setRetryDelays({50, 50});

    server.handler = [](const Request &request) -> QPair<int, QByteArray> {
        if (request.path.endsWith("/api/station_info/KEY"))
            return {200, R"([{"station_id":"7","station_profile_name":"Home","station_callsign":"DO3BOX","station_active":"1"}])"};
        return {404, "{}"};
    };
    QVector<WavelogClient::Station> fetched;
    QObject::connect(&client, &WavelogClient::stationsFetched, [&](bool ok, const QVector<WavelogClient::Station> &list, const QString &) {
        if (ok) fetched = list;
    });
    client.fetchStations(config);
    check(waitFor(&client, &WavelogClient::stationsFetched) && fetched.size() == 1 && fetched[0].id == "7", "stations fetched");
    check(server.requests.last().method == "GET" && server.requests.last().path == "/index.php/api/station_info/KEY", "station_info path");

    int calls = 0;
    server.handler = [&calls](const Request &) -> QPair<int, QByteArray> {
        return ++calls == 1 ? QPair<int, QByteArray>{503, "busy"}
                            : QPair<int, QByteArray>{201, R"({"status":"created","adif_count":1,"adif_errors":0})"};
    };
    QVector<bool> outcomes, retries;
    QObject::connect(&client, &WavelogClient::qsoUploaded, [&](const QString &, bool ok, const QString &, bool retry) {
        outcomes << ok; retries << retry;
    });
    client.uploadQso(config, "DL1X", "<CALL:4>DL1X<EOR>");
    check(waitFor(&client, &WavelogClient::qsoUploaded, 2), "upload finished after retry");
    check(outcomes == QVector<bool>({false, true}) && retries.first(), "server error retried, then created");
    const QJsonObject sent = QJsonDocument::fromJson(server.requests.last().body).object();
    check(server.requests.last().method == "POST" && server.requests.last().path == "/index.php/api/qso" &&
          sent.value("station_profile_id").toString() == "7" && sent.value("string").toString().contains("DL1X"), "qso posted");

    outcomes.clear(); retries.clear();
    const int before = server.requests.size();
    server.handler = [](const Request &) -> QPair<int, QByteArray> {
        return {401, R"({"status":"failed","reason":"station id does not belong to the API key owner."})"};
    };
    client.uploadQso(config, "DL2Y", "<CALL:4>DL2Y<EOR>");
    check(waitFor(&client, &WavelogClient::qsoUploaded), "rejected upload reported");
    QEventLoop settle; QTimer::singleShot(200, &settle, &QEventLoop::quit); settle.exec();
    check(outcomes == QVector<bool>({false}) && !retries.first() && server.requests.size() == before + 1, "rejection not retried");

    server.handler = [](const Request &) -> QPair<int, QByteArray> { return {200, R"({"status":"success"})"}; };
    bool radioOk = false;
    QObject::connect(&client, &WavelogClient::radioSent, [&](bool ok, const QString &) { radioOk = ok; });
    client.sendRadio(config, "MultiModeModem", 14074000, "FT8", -1);
    check(waitFor(&client, &WavelogClient::radioSent) && radioOk && server.requests.last().path == "/index.php/api/radio", "radio sent");

    // retries=false (pending re-send): exactly one attempt even on a server error.
    {
        int attempts = 0;
        server.handler = [&attempts](const Request &) -> QPair<int, QByteArray> { ++attempts; return {503, "busy"}; };
        bool retryFlag = true;
        QMetaObject::Connection c = QObject::connect(&client, &WavelogClient::qsoUploaded,
            [&](const QString &, bool, const QString &, bool willRetry) { retryFlag = willRetry; });
        client.uploadQso(config, "DL3Z", "<CALL:4>DL3Z<EOR>", false);
        check(waitFor(&client, &WavelogClient::qsoUploaded), "single pending attempt reported");
        QEventLoop wait; QTimer::singleShot(200, &wait, &QEventLoop::quit); wait.exec();
        check(attempts == 1 && !retryFlag, "pending re-send does not start its own retries");
        QObject::disconnect(c);
    }

    // Oversized replies are cut off and reported, with and without Content-Length.
    for (const bool noLength : {false, true}) {
        server.omitContentLength = noLength;
        server.handler = [](const Request &) -> QPair<int, QByteArray> {
            return {200, "{\"status\":\"created\",\"pad\":\"" + QByteArray(2 * 1024 * 1024, 'x') + "\"}"};
        };
        bool okFlag = true, retryFlag = true; QString message;
        QMetaObject::Connection c = QObject::connect(&client, &WavelogClient::qsoUploaded,
            [&](const QString &, bool ok, const QString &text, bool willRetry) { okFlag = ok; retryFlag = willRetry; message = text; });
        client.uploadQso(config, "DL4A", "<CALL:4>DL4A<EOR>");
        check(waitFor(&client, &WavelogClient::qsoUploaded) && !okFlag && !retryFlag &&
              message == WavelogClient::replyTooLargeMessage(64 * 1024),
              noLength ? "oversized qso reply without length rejected" : "oversized qso reply rejected");
        QObject::disconnect(c);
        QString stationError;
        QMetaObject::Connection d = QObject::connect(&client, &WavelogClient::stationsFetched,
            [&](bool, const QVector<WavelogClient::Station> &, const QString &error) { stationError = error; });
        client.fetchStations(config);
        check(waitFor(&client, &WavelogClient::stationsFetched) &&
              stationError == WavelogClient::replyTooLargeMessage(1024 * 1024), "oversized station list rejected");
        QObject::disconnect(d);
        QString radioError;
        QMetaObject::Connection e = QObject::connect(&client, &WavelogClient::radioSent,
            [&](bool, const QString &error) { radioError = error; });
        client.sendRadio(config, "MultiModeModem", 14074000, "FT8", -1);
        check(waitFor(&client, &WavelogClient::radioSent) &&
              radioError == WavelogClient::replyTooLargeMessage(16 * 1024), "oversized radio reply rejected");
        QObject::disconnect(e);
    }
    server.omitContentLength = false;

    // QSO reply just under, exactly at and just over the 64 KiB limit, in pieces, with and without length.
    auto sized = [](int size) {
        QByteArray body = R"({"status":"created","adif_count":1,"adif_errors":0,"pad":")";
        const QByteArray tail = "\"}";
        body += QByteArray(size - body.size() - tail.size(), 'x') + tail;
        return body;
    };
    for (const bool noLength : {false, true}) {
        for (const int delta : {-1, 0, 1}) {
            server.omitContentLength = noLength;
            server.bodyChunks = 5;
            const QByteArray body = sized(64 * 1024 + delta);
            server.handler = [body](const Request &) -> QPair<int, QByteArray> { return {201, body}; };
            bool okFlag = false; QString message;
            QMetaObject::Connection c = QObject::connect(&client, &WavelogClient::qsoUploaded,
                [&](const QString &, bool ok, const QString &text) { okFlag = ok; message = text; });
            client.uploadQso(config, "DL5B", "<CALL:4>DL5B<EOR>", false);
            const bool done = waitFor(&client, &WavelogClient::qsoUploaded);
            QObject::disconnect(c);
            const bool expectOk = delta <= 0;
            check(done && okFlag == expectOk &&
                  (expectOk || message == WavelogClient::replyTooLargeMessage(64 * 1024)),
                  (QByteArray("qso reply limit ") + (noLength ? "without" : "with") + " length, size limit" +
                   (delta < 0 ? "-1" : delta == 0 ? "" : "+1")).constData());
        }
    }
    server.omitContentLength = false;
    server.bodyChunks = 1;

    // Second ADIF file with the QSOs whose upload failed.
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("pending.adi");
        const QString a = "<CALL:4>DL1X <QSO_DATE:8>20261115 <TIME_ON:6>010203 <BAND:3>80m <MODE:3>FT8 <COMMENT:12>not <EOR> me <EOR>";
        const QString aAgain = "<CALL:4>DL1X <QSO_DATE:8>20261115 <TIME_ON:6>010203 <BAND:3>80m <MODE:3>FT8 <EOR>";
        const QString aSameMinute = "<CALL:4>DL1X <QSO_DATE:8>20261115 <TIME_ON:6>010245 <BAND:3>80m <MODE:3>FT8 <EOR>";
        const QString b = "<CALL:5>G4XEE <QSO_DATE:8>20261115 <TIME_ON:6>020000 <BAND:3>80m <MODE:3>FT8 <EOR>";
        check(WavelogPendingLog::add(path, a) && WavelogPendingLog::add(path, b), "failed QSOs added");
        check(!WavelogPendingLog::add(path, aAgain), "same QSO not added twice");
        check(WavelogPendingLog::add(path, aSameMinute) && WavelogPendingLog::remove(path, aSameMinute),
              "older record without id: second QSO in the same minute kept apart");
        const QStringList list = WavelogPendingLog::records(path);
        check(list.size() == 2 && WavelogPendingLog::fieldValue(list.at(0), "COMMENT") == "not <EOR> me", "records read back, <EOR> in a comment kept");
        check(QFile::permissions(path) == (QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                           QFileDevice::ReadUser | QFileDevice::WriteUser), "pending file owner-only");
        check(QFile(path).open(QIODevice::ReadOnly) && QFile::exists(path), "pending file exists");
        QFile f(path); f.open(QIODevice::ReadOnly);
        check(f.readAll().contains("<EOH>"), "pending file is a normal ADIF log");
        check(WavelogPendingLog::remove(path, aAgain) && WavelogPendingLog::records(path).size() == 1, "uploaded QSO removed");
        check(WavelogPendingLog::remove(path, b) && !QFile::exists(path), "file removed when empty");
        check(!WavelogPendingLog::remove(path, b), "removing from a missing file is harmless");
        const QString id1 = "<CALL:4>DL1X <QSO_DATE:8>20261115 <TIME_ON:6>010203 <BAND:3>80m <MODE:3>FT8 <APP_M3_QSO_ID:3>abc <EOR>";
        const QString id2 = "<CALL:4>DL1X <QSO_DATE:8>20261115 <TIME_ON:6>010203 <BAND:3>80m <MODE:3>FT8 <APP_M3_QSO_ID:3>def <EOR>";
        check(WavelogPendingLog::add(path, id1) && WavelogPendingLog::add(path, id2) &&
              WavelogPendingLog::records(path).size() == 2, "same call and second, different id: both kept");
        check(!WavelogPendingLog::add(path, id1), "same id not added twice (idempotent retry)");
        check(WavelogPendingLog::remove(path, id1) && WavelogPendingLog::records(path).size() == 1 &&
              WavelogPendingLog::fieldValue(WavelogPendingLog::records(path).at(0), "APP_M3_QSO_ID") == "def",
              "upload of one id removes only that QSO");
        // P-62 no. 9: lengths are bytes, umlauts in several fields.
        const QString umlaut = QString::fromUtf8("<CALL:5>OE1XX <QSO_DATE:8>20261228 <TIME_ON:6>111213 <BAND:3>40m <MODE:3>FT8 <NAME:11>Jürgen Öl <QTH:13>Köln-Süd ä <COMMENT:5>ß<x> <APP_M3_QSO_ID:3>uml <EOR>");
        check(WavelogPendingLog::add(path, umlaut), "QSO with umlauts added");
        const QString back = WavelogPendingLog::records(path).value(1);
        check(back == umlaut && WavelogPendingLog::fieldValue(back, "QTH") == QString::fromUtf8("Köln-Süd ä") &&
              WavelogPendingLog::fieldValue(back, "APP_M3_QSO_ID") == "uml", "umlauts: every field read back");
        // Not readable is not empty.
        const auto bytes = [&path] { QFile in(path); return in.open(QIODevice::ReadOnly) ? in.readAll() : QByteArray(); };
        const QByteArray full = bytes();
        const QString id3 = "<CALL:4>DL3X <QSO_DATE:8>20261228 <TIME_ON:6>010203 <BAND:3>80m <MODE:3>FT8 <APP_M3_QSO_ID:3>ghi <EOR>";
        QString why;
        QFile::setPermissions(path, QFileDevice::Permissions());
        if (!QFile(path).open(QIODevice::ReadOnly)) {   // not as root
            check(!WavelogPendingLog::add(path, id3, &why) && !why.isEmpty(), "unreadable file: nothing written, error reported");
            why.clear();
            check(!WavelogPendingLog::remove(path, umlaut, &why) && !why.isEmpty(), "unreadable file: nothing removed");
        }
        QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        check(bytes() == full, "unreadable file: content unchanged");
        {   // the same where permissions do not count (root): a path that cannot be read as a file
            const QString folder = dir.filePath("folder.adi");
            QDir().mkpath(folder);
            why.clear();
            check(!WavelogPendingLog::add(folder, id3, &why) && !why.isEmpty() && QFileInfo(folder).isDir(), "not readable: error, nothing replaced");
        }
        {
            QLockFile other(path + ".lock");
            other.lock();
            why.clear();
            check(!WavelogPendingLog::add(path, id3, &why) && !why.isEmpty() && bytes() == full, "in use by another process: unchanged, error reported");
        }
        check(WavelogPendingLog::add(path, id3) && WavelogPendingLog::records(path).size() == 3, "afterwards added to the waiting ones");
        {
            QFile broken(path);
            broken.open(QIODevice::WriteOnly);
            broken.write(QByteArray(200, '\0'));
        }
        check(WavelogPendingLog::add(path, id3) && WavelogPendingLog::records(path).size() == 1 &&
              QDir(dir.path()).entryList({"pending.adi.damaged-*"}).size() == 1, "damaged file kept under another name");
    }

    {   // A redirect to another origin is not followed: the API key (body or URL) must not reach that host.
        FakeServer origin, other;
        other.handler = [](const Request &) -> QPair<int, QByteArray> { return {201, R"({"status":"created","adif_count":1,"adif_errors":0})"}; };
        origin.extraHeaders = "Location: http://127.0.0.1:" + QByteArray::number(other.server.serverPort()) + "/index.php/api/qso\r\n";
        origin.handler = [](const Request &) -> QPair<int, QByteArray> { return {307, "{}"}; };
        WavelogClient redirected;
        redirected.setRetryDelays({});
        WavelogClient::Config target{origin.url(), "KEY", "7"};
        bool uploadedOk = true;
        QObject::connect(&redirected, &WavelogClient::qsoUploaded, [&](const QString &, bool ok) { uploadedOk = ok; });
        redirected.uploadQso(target, "DL6C", "<CALL:4>DL6C<EOR>", false);
        check(waitFor(&redirected, &WavelogClient::qsoUploaded), "redirected upload reported");
        origin.extraHeaders = "Location: http://127.0.0.1:" + QByteArray::number(other.server.serverPort()) + "/index.php/api/station_info/KEY\r\n";
        redirected.fetchStations(target);
        check(waitFor(&redirected, &WavelogClient::stationsFetched), "redirected station request reported");
        QEventLoop settle; QTimer::singleShot(200, &settle, &QEventLoop::quit); settle.exec();
        check(origin.requests.size() == 2 && other.requests.isEmpty(), "redirect to another origin not followed");
        check(!uploadedOk, "redirected upload is not reported as uploaded");
    }

    std::cout << "PASS endpoint/payloads/replies/stations/upload+retry/rejection/radio/pending file/redirect\n";
    return 0;
}
