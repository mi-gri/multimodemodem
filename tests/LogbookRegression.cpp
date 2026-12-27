#include <QDir>
#include "logbook/AdifLogbook.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <iostream>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    bool ok = true;
    auto check = [&](bool result, const char *name) { std::cout << (result ? "PASS " : "FAIL ") << name << '\n'; ok &= result; };
    const auto records = AdifLogbook::parseAdif("<CALL:6>IZ6NNH <COMMENT:5><EOH> <MODE:3>FT8 <EOR>");
    check(records.size() == 1 && records[0].callsign == "IZ6NNH" && records[0].comment == "<EOH>", "EOH inside headerless COMMENT");
    if (!records.isEmpty()) check(!AdifLogbook::entryToAdif(records[0]).contains("QSO_DATE"), "missing date stays missing");
    const auto spaces = AdifLogbook::parseAdif("<CALL:6>IZ6NNH <COMMENT:6>a  b c <EOR>");
    check(!spaces.isEmpty() && AdifLogbook::entryToAdif(spaces[0]).contains("a  b c"), "preserve repeated spaces");
    const auto paddedHeader = AdifLogbook::parseAdif("<PROGRAMID:5><EOH>< EOH ><CALL:6>IZ6NNH <EOR>");
    check(paddedHeader.size() == 1 && paddedHeader[0].callsign == "IZ6NNH", "length-aware padded header delimiter");
    QTemporaryDir dir;
    check(dir.isValid(), "temporary directory");
    AdifLogbook first(dir.filePath("log.adi")), second(dir.filePath("log.adi"));
    check(first.load() && second.load(), "load empty snapshots");
    LogbookEntry entry; entry.callsign = "IZ6NNH"; entry.mode = "FT8";
    check(first.append(entry), "first append");
    QString error;
    check(!second.append(entry, &error) && error.contains("externally"), "stale writer rejected");
    check(second.load() && second.count() == 1, "existing QSO retained");
    entry.callsign = "K1ABC";
    check(second.append(entry) && first.load() && first.count() == 2, "reload and append");
    // New QSOs are appended; QSOs another program (WSJT-X) appended meanwhile
    // are taken over, any other external change still requires a reload.
    const QString path = dir.filePath("log.adi");
    auto readFile = [&] { QFile f(path); f.open(QIODevice::ReadOnly); return f.readAll(); };
    const QByteArray beforeAppend = readFile();
    entry.callsign = "DL1AAA";
    check(first.append(entry) && readFile().startsWith(beforeAppend) && first.count() == 3, "append keeps existing bytes");
    {QFile f(path); f.open(QIODevice::Append); f.write("<call:6>G0JEIX <mode:3>FT8 <eor>");}   // no trailing newline
    entry.callsign = "SP2XYZ";
    check(first.append(entry) && first.count() == 5, "external append taken over");
    AdifLogbook fresh(path);
    check(fresh.load() && fresh.count() == 5 && fresh.containsCallsign("G0JEIX") && fresh.containsCallsign("SP2XYZ"), "file holds both QSOs intact");
    const QByteArray full = readFile();
    {QFile f(path); f.open(QIODevice::WriteOnly); f.write(QByteArray(full).replace("DL1AAA", "DL1AAB"));}
    entry.callsign = "OK1ABC";
    check(!first.append(entry, &error) && error.contains("externally"), "rewritten file still rejected");
    const QString largePath = dir.filePath("large.adi");
    const QByteArray largePrefix = QByteArray("<CALL:6>G0JEIX <MODE:3>FT8 <EOR>\n").repeated(4096);
    {
        QFile file(largePath);
        check(file.open(QIODevice::WriteOnly) && file.write(largePrefix) == largePrefix.size(),
              "create ADIF spanning multiple hash blocks");
    }
    AdifLogbook large(largePath);
    check(large.load() && large.append(entry) && large.append(entry) && large.count() == 4098,
          "successive appends retain a valid streaming digest");
    {
        QFile file(largePath);
        check(file.open(QIODevice::ReadOnly) && file.read(largePrefix.size()) == largePrefix,
              "streamed append preserves the entire prefix");
    }
    {   // P-62: Latin-1/Windows-1252 values survive a rewrite of the whole file; a backup is made before it
        const QString latinPath = dir.filePath("latin.adi");
        const QByteArray original = "from another program \xE4\n<EOH>\n<CALL:6>DL1AAA <NAME:6>J\xFCrgen <QTH:4>K\xF6ln <COMMENT:3>5 \x80 <MODE:3>FT8 <EOR>\n"
                                    "<CALL:6>DL2BBB <NAME:7>J\xC3\xBCrgen <MODE:3>FT8 <EOR>\n<CALL:6>F4AAAA <NAME:4>Ren\xE9 <MODE:3>FT8 <EOR>\n";
        const auto put = [](const QString &file, const QByteArray &bytes) { QFile f(file); if (f.open(QIODevice::WriteOnly)) f.write(bytes); };
        const auto get = [](const QString &file) { QFile f(file); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); };
        put(latinPath, original);
        AdifLogbook latin(latinPath);
        const QString jurgen = QString::fromUtf8("J\xC3\xBCrgen"), koeln = QString::fromUtf8("K\xC3\xB6ln"), rene = QString::fromUtf8("Ren\xC3\xA9");
        check(latin.load() && latin.count() == 3 && latin.records().at(0).name == jurgen && latin.records().at(0).qth == koeln &&
              latin.records().at(0).comment == QString::fromUtf8("5 \xE2\x82\xAC") && latin.records().at(1).name == jurgen && latin.records().at(2).name == rene, "Latin-1 and UTF-8 values read");
        const QString importPath = dir.filePath("import.adi");
        put(importPath, "<CALL:6>DL3CCC <NAME:6>G\xFCnter <COMMENT:6>tnx <3 <MODE:3>FT8 <EOR>\n");
        int count = 0; QString why;
        check(latin.importAdif(importPath, &count, &why) && count == 1, "import with a Latin-1 name and the comment \"tnx <3\"");
        const QDir backups(dir.filePath("m3-logbook-backup"));
        const QStringList kept = backups.entryList({"latin.adi.*.bak"}, QDir::Files, QDir::Name);
        check(kept.size() == 1 && get(backups.filePath(kept.value(0))) == original, "backup before the rewrite holds the original bytes");
        AdifLogbook after(latinPath);
        check(after.load() && after.count() == 4 && after.writeBlock() == AdifLogbook::WriteBlock::None && after.records().at(0).name == jurgen &&
              after.records().at(0).qth == koeln && after.records().at(2).name == rene && after.records().at(3).name == QString::fromUtf8("G\xC3\xBCnter") &&
              after.records().at(3).comment == "tnx <3" && !get(latinPath).contains("\xEF\xBF\xBD"), "all values intact after the rewrite, logbook not blocked");
        for (int i = 0; i < 12; ++i) check(after.save(), "rewrite");
        check(backups.entryList({"latin.adi.*.bak"}, QDir::Files).size() == 10, "the newest ten backups are kept");
        // a tag cut off inside a value is still found
        const auto blocked = [&](const QByteArray &bytes) { const QString file = dir.filePath("cut.adi"); put(file, bytes); AdifLogbook book(file); book.load(); return book.writeBlock() == AdifLogbook::WriteBlock::Merged; };
        check(blocked("<CALL:8>DL1<call:5>K1ABC <mode:3>FT8 <eor>\n") && blocked("<CALL:6>DL1AAA <COMMENT:9>tnx <MODE:3>FT8 <EOR>\n") &&
              blocked("<CALL:6>DL1AAA <COMMENT:7>tnx <eor>\n<CALL:6>DL2AAA <EOR>\n") && blocked("<CALL:5>DL<CA<EOR>\n"), "cut-off records still block");
        check(!blocked("<CALL:6>DL1AAA <COMMENT:6>tnx <3 <MODE:3>FT8 <EOR>\n") && !blocked("<CALL:6>DL1AAA <COMMENT:6>tnx <3<EOR>\n") &&
              !blocked("<CALL:6>DL1AAA <COMMENT:5>a <b <EOR>\n"), "\"<\" in a comment does not block");
    }
    const auto legacyFields = AdifLogbook::parseAdif("<CALL:6>IZ6NNH <APP_MADMODEM_QSO_ID:3>abc <EOR>");   // m3-compat
    check(legacyFields.size() == 1 && legacyFields[0].adifFields.value("APP_M3_QSO_ID") == "abc" &&
          !legacyFields[0].adifFields.contains("APP_MADMODEM_QSO_ID"), "fields written before the rename are read as APP_M3_*");   // m3-compat
    const auto malformed = AdifLogbook::parseAdif("<CALL:2147483647>X");
    check(malformed.isEmpty(), "oversized field rejected without overflow");
    const auto hostileName = AdifLogbook::parseAdif("<CALL:6>IZ6NNH <APP_X%3:12><CALL:4>EVIL <EOR>");
    check(hostileName.size() == 1 && hostileName[0].callsign == "IZ6NNH" && !hostileName[0].adifFields.contains("APP_X%3"),
          "field name with '%' is dropped with its value");
    if (!hostileName.isEmpty()) {
        LogbookEntry injected = hostileName[0];
        injected.adifFields.insert("APP_Y%1", "<CALL:4>EVIL");
        injected.adifFieldOrder.append("APP_Y%1");
        const QString written = AdifLogbook::entryToAdif(injected);
        check(!written.contains("EVIL") && written.contains("<CALL:6>IZ6NNH"), "hostile field name is not written");
    }
    return ok ? 0 : 1;
}
