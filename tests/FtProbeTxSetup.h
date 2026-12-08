#pragma once
// FT UI probes: a known 20 m dial without CAT and without PTT, so the TX band
// check accepts scheduled messages instead of opening a modal "no frequency"
// dialog (which blocks an offscreen run) and nothing can key a radio.
#include "mainwindow.h"
#include <QStringList>

inline void m3ProbeTestTxStation(MainWindow &w)
{
    w.m_settings.pttMethod = "none";
    w.m_settings.hamlibCatEnabled = false;
    w.m_settings.bandsConfigured = true;
    w.m_settings.txBands = QStringList{"20m"};
    w.m_manualDialHz = 14074000.0;
}
