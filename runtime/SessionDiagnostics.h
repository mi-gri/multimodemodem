// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "LogLevel.h"
#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
struct AudioBlock;
class AppSettings;
class SessionDiagnostics {
public:
    explicit SessionDiagnostics(size_t queueLimitBytes = 32 * 1024 * 1024);
    ~SessionDiagnostics();
    static SessionDiagnostics &instance();
    static QString defaultFolder();
    static int pruneFolder(const QString &folder, qint64 maxBytes, int maxFiles);
    static void installQtCapture();
    static void restoreQtCapture();
    bool start(const QString &folder);
    void stop();
    bool flush(int timeoutMs = 2000);
    bool enabled() const { return m_active.load(std::memory_order_relaxed); }
    void setLevel(M3::LogLevel level) { m_level.store(level, std::memory_order_relaxed); }
    bool recordsAt(M3::LogLevel required) const {
        const auto level = m_level.load(std::memory_order_relaxed);
        return enabled() && level != M3::LogLevel::Off && M3::logsAt(level, required);
    }
    QString path() const;
    QString error() const;
    quint64 lost() const;
    void record(const QString &category, QJsonObject fields = {});
    void audio(const QString &stage, const AudioBlock &block);
    void settings(const AppSettings &settings);
private:
    void stopLocked();
    void run();
    const size_t m_limit;
    std::atomic<bool> m_active{false};
    std::atomic<M3::LogLevel> m_level{M3::LogLevel::Detail};
    mutable std::mutex m_mutex;
    std::mutex m_control;
    std::condition_variable m_cv;
    std::deque<QJsonObject> m_queue;
    size_t m_bytes = 0;
    quint64 m_sequence = 0, m_lost = 0, m_flushRequest = 0, m_flushDone = 0;
    bool m_stopping = false, m_ready = false;
    QString m_path, m_error;
    std::thread m_thread;
};
