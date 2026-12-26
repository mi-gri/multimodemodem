// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "JttyFec.h"

#include <functional>
#include <vector>

namespace M3Jtty {

/**
 * @brief JTTY receiver for the whole audio passband, port of jtty_mdecode of WSJT-X 3.3.0-beta14.
 *
 * Audio at 12 kHz goes in continuously. Every quarter frame (0.472 s) one window of 1.25 frames is searched for the
 * sync sequence, first around the operator's frequency with a lower threshold, then in channels over the passband. A
 * decoded signal is subtracted and the window (and the three before it) searched again, so weaker signals below it
 * appear. Frames of one station become one message that grows. Not thread safe; no Qt.
 */
class Receiver
{
public:
    struct Settings
    {
        int lowHz = 200;               // searched range of the lowest tone
        int highHz = 2800;
        double focusHz = 1500.0;       // operator's frequency
        double focusToleranceHz = 50.0;
    };
    struct Message
    {
        std::uint64_t id = 0;          // the same for all updates of a message
        std::string text;              // everything received so far; " ... " where frames are missing
        double frequencyHz = 0.0;      // lowest tone
        double startSeconds = 0.0;     // since the first sample
        double latestSeconds = 0.0;    // start of the last frame
        double snrDb = 0.0;            // of the first frame, in 2500 Hz
        bool complete = false;         // end-of-message received
        bool ended = false;            // no further update
    };
    using Callback = std::function<void(const Message &)>;

    explicit Receiver(Callback callback);
    ~Receiver();
    Receiver(const Receiver &) = delete;
    Receiver &operator=(const Receiver &) = delete;

    void setSettings(const Settings &settings);
    void process(const float *samples, std::size_t count);   // 12 kHz, full scale 1.0
    void finish();                                           // searches the rest and ends all messages
    void reset();

    double lagSeconds() const;         // audio waiting to be searched beyond the window needed anyway

private:
    struct Engine;
    std::unique_ptr<Engine> m_engine;
};

} // namespace M3Jtty
