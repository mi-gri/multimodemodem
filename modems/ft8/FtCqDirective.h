// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <functional>

/**
 * @brief Directed CQ handling for FT8/FT4 ("CQ DX", "CQ NA", "CQ USA" ...).
 *
 * Pure rules without cty.dat access: the caller supplies the continent and
 * ADIF DXCC number of both stations.  Used by Auto QSO to skip directed CQs
 * the own station does not fit, and to work only stations inside the own CQ
 * destination.  Unknown modifiers (POTA, TEST, WW, frequencies ...) and
 * stations without a cty.dat entry never block a QSO. Any DXCC prefix (PA, DL, 9A) is resolved by a function of the caller.
 */
namespace FtCqDirective {

struct Station
{
    QString continent;   // cty.dat continent: EU, AF, AS, NA, SA, OC, AN
    QString dxcc;        // ADIF DXCC entity number as text
};

enum class Scope { Any, Dx, Continent, Dxcc };

struct Target
{
    Scope scope = Scope::Any;
    QString continent;
    QStringList dxcc;
};

/// "CQ DX" from a station on my continent / in my country is not for me.
enum class DxRule { Continent, Country };

enum class Fit { Yes, No, Unknown };

/// The directive token of a CQ ("DX" in "CQ DX K1ABC FN42"), or empty.
inline QString modifier(const QStringList &parts, const QString &cqCall)
{
    if (parts.size() < 3 || parts.at(0).trimmed().toUpper() != QStringLiteral("CQ")) {
        return QString();
    }
    const QString token = parts.at(1).trimmed().toUpper();
    if (token.isEmpty() || token == cqCall.trimmed().toUpper()) {
        return QString();
    }
    return token;
}

/// DXCC number (ADIF, text) of a country prefix; empty if there is none.
using PrefixToDxcc = std::function<QString(const QString &)>;

/// A prefix written with letters only means the whole country as operators see it: "CQ EA" is also for the Canary Islands,
/// "CQ UA" for all of Russia. A prefix with a digit (EA8, UA9) names one entity.
inline QStringList countryOf(const QString &prefix, const QString &dxcc)
{
    static const QRegularExpression digit(QStringLiteral("[0-9]"));
    static const QList<QStringList> groups = {
        {QStringLiteral("291"), QStringLiteral("6"), QStringLiteral("110")},                            // USA, Alaska, Hawaii
        {QStringLiteral("54"), QStringLiteral("15"), QStringLiteral("126")},                            // Russia, Kaliningrad
        {QStringLiteral("281"), QStringLiteral("21"), QStringLiteral("29"), QStringLiteral("32")},      // Spain and its islands
        {QStringLiteral("272"), QStringLiteral("149"), QStringLiteral("256")},                          // Portugal, Azores, Madeira
        {QStringLiteral("248"), QStringLiteral("225")},                                                 // Italy, Sardinia
        {QStringLiteral("227"), QStringLiteral("214")},                                                 // France, Corsica
        {QStringLiteral("224"), QStringLiteral("5")},                                                   // Finland, Aland
        {QStringLiteral("236"), QStringLiteral("40"), QStringLiteral("45")}};                           // Greece, Crete, Dodecanese
    if (!digit.match(prefix).hasMatch())
        for (const QStringList &group : groups)
            if (group.first() == dxcc) return group;
    return {dxcc};
}

inline Target targetFor(const QString &modifierText, const PrefixToDxcc &prefixToDxcc = {})
{
    const QString m = modifierText.trimmed().toUpper();
    Target t;
    if (m == QStringLiteral("DX")) {
        t.scope = Scope::Dx;
    } else if (m == QStringLiteral("EU") || m == QStringLiteral("AF") || m == QStringLiteral("AS") ||
               m == QStringLiteral("NA") || m == QStringLiteral("SA") || m == QStringLiteral("OC") ||
               m == QStringLiteral("AN")) {
        t.scope = Scope::Continent;
        t.continent = m;
    } else if (m == QStringLiteral("USA") || m == QStringLiteral("US")) {
        t.scope = Scope::Dxcc;
        t.dxcc = QStringList{QStringLiteral("291"), QStringLiteral("6"), QStringLiteral("110")};  // USA, Alaska, Hawaii
    } else if (m == QStringLiteral("JA")) {
        t.scope = Scope::Dxcc;
        t.dxcc = QStringList{QStringLiteral("339")};
    } else if (m == QStringLiteral("VK")) {
        t.scope = Scope::Dxcc;
        t.dxcc = QStringList{QStringLiteral("150")};
    } else if (m == QStringLiteral("ZL")) {
        t.scope = Scope::Dxcc;
        t.dxcc = QStringList{QStringLiteral("170")};
    } else if (prefixToDxcc && !m.isEmpty() && m != QStringLiteral("DE") && m != QStringLiteral("UK")) {
        // "CQ DE K1ABC" is "from", and UK is Uzbekistan by prefix but hardly ever meant so: both for everybody.
        const QString dxcc = prefixToDxcc(m);
        if (!dxcc.isEmpty()) {
            t.scope = Scope::Dxcc;
            t.dxcc = countryOf(m, dxcc);
        }
    }
    return t;
}

/**
 * @brief Does @p station belong to @p target?
 *
 * For "DX" the reference is the other end: the CQ caller when answering a
 * CQ, my own station when judging a caller to my CQ.
 */
inline Fit fits(const Target &target, const Station &station, const Station &reference, DxRule dxRule)
{
    switch (target.scope) {
    case Scope::Any:
        return Fit::Yes;
    case Scope::Continent:
        if (station.continent.isEmpty()) return Fit::Unknown;
        return station.continent == target.continent ? Fit::Yes : Fit::No;
    case Scope::Dxcc:
        if (station.dxcc.isEmpty()) return Fit::Unknown;
        return target.dxcc.contains(station.dxcc) ? Fit::Yes : Fit::No;
    case Scope::Dx:
        if (dxRule == DxRule::Country) {
            if (station.dxcc.isEmpty() || reference.dxcc.isEmpty()) return Fit::Unknown;
            return station.dxcc != reference.dxcc ? Fit::Yes : Fit::No;
        }
        if (station.continent.isEmpty() || reference.continent.isEmpty()) return Fit::Unknown;
        return station.continent != reference.continent ? Fit::Yes : Fit::No;
    }
    return Fit::Unknown;
}

} // namespace FtCqDirective
