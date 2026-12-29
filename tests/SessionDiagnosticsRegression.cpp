// SPDX-License-Identifier: GPL-3.0-or-later
#include "runtime/SessionDiagnostics.h"
#include "GzipLogRead.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonArray>
#include <QProcess>
#include <QFileInfo>
#include <QThread>
#include <QDateTime>
#ifdef Q_OS_UNIX
#include <sys/resource.h>
#endif
#include <iostream>
#include <cstdlib>
#include <thread>
#include <vector>
static void check(bool v,const char *why){if(!v){std::cerr<<why<<'\n';std::exit(1);}}
static QVector<QJsonObject> read(const QString &p){QVector<QJsonObject> rows;for(const auto &line:readGzipLog(p).split('\n')){if(line.isEmpty())continue;QJsonParseError err;auto d=QJsonDocument::fromJson(line,&err);check(err.error==QJsonParseError::NoError,"valid JSONL");rows.append(d.object());}return rows;}
int main(int argc,char **argv){QCoreApplication app(argc,argv);app.setApplicationName("M3DiagnosticsRegression");
 if(argc==3&&QString(argv[1])=="--messages"){
  auto &capture=SessionDiagnostics::instance();
  capture.setLevel(M3::LogLevel::Debug);
  SessionDiagnostics::installQtCapture();
  check(capture.start(QString::fromLocal8Bit(argv[2])),"message capture start");
  qDebug("diagnostic debug regression");
  qInfo("diagnostic info regression");
  qWarning("diagnostic warning regression");
  qCritical("diagnostic critical regression");
  capture.stop();
  SessionDiagnostics::restoreQtCapture();
  return 0;
 }
 if(argc==3&&QString(argv[1])=="--fatal"){
#ifdef Q_OS_UNIX
  const rlimit noCore{0,0};setrlimit(RLIMIT_CORE,&noCore);
#endif
  SessionDiagnostics::installQtCapture();check(SessionDiagnostics::instance().start(QString::fromLocal8Bit(argv[2])),"fatal start");qFatal("diagnostic fatal regression");}
 QTemporaryDir dir;check(dir.isValid(),"temporary folder");SessionDiagnostics log;
 check(!log.enabled(),"default disabled");log.record("off");check(QDir(dir.path()).entryList(QDir::Files).isEmpty(),"off creates no files");
 const auto folder=dir.path()+QString::fromUtf8("/log con spazi è");check(log.start(folder),"start Unicode folder");const auto first=log.path();
 log.record("periodic-flush");QThread::msleep(350);
 check(readGzipLog(first,true).contains("periodic-flush"),"idle periodic flush exposes recent events without explicit barrier");
 std::vector<std::thread> writers;for(int t=0;t<6;++t)writers.emplace_back([&,t]{for(int i=0;i<500;++i)log.record("concurrent",{{"producer",t},{"item",i}});});for(auto &t:writers)t.join();
 log.record("secrets",{{"password","SECRET_A"},{"nested",QJsonObject{{"token","SECRET_B"},{"message","Authorization: Bearer SECRET_C password=SECRET_D"}}}});
 log.record("secrets-2",{{"error","Error transferring https://log.example/index.php/api/station_info/SECRET_E - server replied: Not Found"},{"text","secret=SECRET_F key=SECRET_G"},{"login","open https://user:SECRET_H@log.example/index.php and ftp://SECRET_I@host"},{"mail","73 de do3box@example.org, https://log.example/a@b"}});
 check(log.flush(),"explicit flush barrier");
 check(first.endsWith(".jsonl.gz"),"standard gzip filename");
 const auto live=readGzipLog(first,true);check(live.contains("SECRET_")==false&&live.contains("[redacted]"),"flushed live gzip is readable and redacted before shutdown");
 check(live.contains("https://[redacted]@log.example")&&live.contains("do3box@example.org")&&live.contains("log.example/a@b"),"login in an address redacted, other @ kept");
 check(!live.contains("session.end"),"live log is not falsely marked complete");
 log.stop();auto rows=read(first);int count=0;quint64 last=0;
 for(const auto &r:rows){if(r.contains("seq")){const auto seq=r["seq"].toString().toULongLong();check(seq==last+1,"strict admission order");last=seq;}if(r["event"]=="concurrent")++count;}
 check(count==3000&&log.lost()==0,"all concurrent records retained");check(rows.last()["event"]=="session.end"&&rows.last()["complete"].toBool(),"shutdown drains and writes complete footer");
 const auto plain=readGzipLog(first);check(!plain.contains("SECRET_"),"recursive redaction after decompression");
 check(QFileInfo(first).size()*2<plain.size(),"gzip materially reduces representative JSONL size");
 const auto exportPath=qEnvironmentVariable("M3_DIAGNOSTICS_TEST_EXPORT");if(!exportPath.isEmpty())check(QFile::copy(first,exportPath),"export compressed test fixture");
 check(log.start(folder),"restart");const auto second=log.path();check(first!=second,"unique path preserves earlier file");log.stop();check(read(first).size()==rows.size(),"no overwrite");
 QFile blocker(dir.path()+"/blocker");check(blocker.open(QIODevice::WriteOnly),"create blocker");blocker.write("x");blocker.close();check(!log.start(blocker.fileName()+"/sub"),"bad folder reports failure");check(!log.error().isEmpty(),"visible error");check(log.start(folder),"recover after error");log.stop();
 SessionDiagnostics pressure(64);check(pressure.start(folder),"pressure start");for(int i=0;i<100;++i)pressure.record("pressure",{{"payload",QString(500,'x')}});pressure.stop();auto losses=read(pressure.path());bool marker=false;for(const auto &r:losses)if(r["event"]=="diagnostic.loss")marker=true;check(marker&&pressure.lost()>0&&!losses.last()["complete"].toBool(),"overflow explicitly marked incomplete");
 const auto crashFolder=dir.path()+"/crash";QProcess child;child.start(QCoreApplication::applicationFilePath(),{"--fatal",crashFolder});
 check(child.waitForFinished(10000)&&child.exitCode()!=0,"fatal child terminated");
 const auto crashes=QDir(crashFolder).entryList({"*.jsonl.gz"},QDir::Files);check(crashes.size()==1,"fatal log preserved");
 const auto recovered=readGzipLog(QDir(crashFolder).filePath(crashes.first()),true);
 check(recovered.contains("diagnostic fatal regression")&&!recovered.contains("session.end"),"fatal barrier preserves readable prefix without a false complete footer");
 const auto messageFolder=dir.path()+"/messages";
 QProcess messages;
 auto environment=QProcessEnvironment::systemEnvironment();
 environment.insert("QT_LOGGING_RULES","*.debug=true\n*.info=true");
 messages.setProcessEnvironment(environment);
 messages.start(QCoreApplication::applicationFilePath(),{"--messages",messageFolder});
 check(messages.waitForFinished(10000)&&messages.exitCode()==0,"message child completed");
 const auto console=messages.readAllStandardError();
 check(!console.contains("diagnostic debug regression")&&!console.contains("diagnostic info regression"),"routine diagnostics are quiet on stderr");
 check(console.contains("diagnostic warning regression")&&console.contains("diagnostic critical regression"),"warning and critical messages remain visible");
 const auto messageLogs=QDir(messageFolder).entryList({"*.jsonl.gz"},QDir::Files);
 check(messageLogs.size()==1,"message gzip exists");
 const auto captured=readGzipLog(QDir(messageFolder).filePath(messageLogs.first()));
 check(captured.contains("diagnostic debug regression")&&captured.contains("diagnostic info regression")&&
       captured.contains("diagnostic warning regression")&&captured.contains("diagnostic critical regression"),"all severities are recorded");
 {
  using M3::LogLevel;
  SessionDiagnostics levels;
  check(levels.start(dir.path()+"/levels"),"verbosity fixture opens");
  levels.setLevel(LogLevel::Error);
  levels.record("tx.swr_abort", {{"marker", "kept_error"}});
  levels.record("rx.message.delivery", {{"marker", "excluded_info"}});
  levels.setLevel(LogLevel::Info);
  levels.record("rx.message.delivery", {{"marker", "kept_info"}});
  levels.record("ft.automation", {{"marker", "excluded_detail"}});
  levels.setLevel(LogLevel::Detail);
  levels.record("ft.automation", {{"marker", "kept_detail"}});
  levels.record("hamlib.trace", {{"marker", "excluded_debug"}});
  levels.setLevel(LogLevel::Debug);
  levels.record("hamlib.trace", {{"marker", "kept_debug"}});
  levels.setLevel(LogLevel::Off);
  levels.record("tx.swr_abort", {{"marker", "excluded_off"}});
  const auto path = levels.path();
  levels.stop();
  const auto data = readGzipLog(path);
  check(data.contains("kept_error") && data.contains("kept_info") &&
        data.contains("kept_detail") && data.contains("kept_debug"), "enabled event classes");
  check(!data.contains("excluded_"), "disabled event classes");
 }
 {const auto keep=dir.path()+"/retention";QDir().mkpath(keep);const auto now=QDateTime::currentDateTimeUtc();
  const QStringList names{"MultiModeModem_1.jsonl.gz","MultiModeModem_2.jsonl.gz","MadModem_3.jsonl.gz","MultiModeModem_4.jsonl.gz","notes.jsonl.gz","readme.txt"};
  for(int i=0;i<names.size();++i){QFile f(keep+"/"+names[i]);check(f.open(QIODevice::WriteOnly)&&f.write(QByteArray(100,'x'))==100,"retention fixture");f.flush();f.setFileTime(now.addSecs(-3600*(names.size()-i)),QFileDevice::FileModificationTime);f.close();}
  check(SessionDiagnostics::pruneFolder(keep,250,50)==2,"oldest recordings beyond the size limit removed");
  check(!QFile::exists(keep+"/MultiModeModem_1.jsonl.gz")&&!QFile::exists(keep+"/MultiModeModem_2.jsonl.gz")&&QFile::exists(keep+"/MadModem_3.jsonl.gz")&&
        QFile::exists(keep+"/MultiModeModem_4.jsonl.gz")&&QFile::exists(keep+"/notes.jsonl.gz")&&QFile::exists(keep+"/readme.txt"),"newest kept, foreign files untouched");
  check(SessionDiagnostics::pruneFolder(keep,1000,1)==1&&QFile::exists(keep+"/MultiModeModem_4.jsonl.gz"),"file count limit keeps the newest");}
 std::cout<<"PASS gzip CRC/JSONL / live flush / fatal prefix / 3000 concurrent events / sequence / drain / Unicode / collision / error-recovery / decompressed redaction / overflow; plain="<<plain.size()<<" gzip="<<QFileInfo(first).size()<<'\n';
}
