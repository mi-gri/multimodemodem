#include "RuntimeI18n.h"
#include "ProductName.h"

#include <QCoreApplication>
#include <QFile>
#include <QRegularExpression>
#include <QTranslator>
#include <QThread>
#include <QVector>
#include <algorithm>
#include <QHash>
#include <QTextStream>
#include <QtGlobal>

namespace {

QString g_languageCode = QStringLiteral("en");
QHash<QString, QString> g_translations;
QHash<QString, QString> g_reverse;   // current-language text -> key, built on demand

QHash<QString, QString> loadCatalogue(const QString &code)
{
    QHash<QString, QString> out;
    QFile file(QStringLiteral(":/translations/ui_%1.ini").arg(code));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return out;
    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char('['))) continue;
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) continue;
        QString value = line.mid(eq + 1).trimmed();
        value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
        out.insert(line.left(eq).trimmed(), ProductName::brand(value));
    }
    return out;
}

QString normalizeSourceKey(const QString &source)
{
    QString normalized;
    normalized.reserve(source.size());

    for (const QChar ch : source) {
        if (ch.isLetterOrNumber()) {
            normalized.append(ch.toLower());
        } else if (!normalized.endsWith(QLatin1Char('_'))) {
            normalized.append(QLatin1Char('_'));
        }
    }

    while (normalized.startsWith(QLatin1Char('_'))) normalized.remove(0, 1);
    while (normalized.endsWith(QLatin1Char('_'))) normalized.chop(1);
    if (normalized.isEmpty()) normalized = QStringLiteral("empty");
    if (normalized.size() > 90) normalized = normalized.left(90);
    return normalized;
}

bool looksLikeBadGeneratedValue(const QString &value, const QString &normalized, const QString &source)
{
    const QString t = value.trimmed();
    if (t.isEmpty()) return true;
    if (t == normalized) return true;
    if (t == source.trimmed() && t.contains(QLatin1Char('_'))) return true;
    if (t.contains(QLatin1Char('_')) && !t.contains(QLatin1Char(' ')) && t.toLower() == t) return true;
    if (t.endsWith(QStringLiteral(".h"), Qt::CaseInsensitive) ||
        t.endsWith(QStringLiteral(".cpp"), Qt::CaseInsensitive) ||
        t.endsWith(QStringLiteral(".moc"), Qt::CaseInsensitive) ||
        t.contains(QStringLiteral("../"))) {
        return true;
    }
    return false;
}

const QHash<QString, QString> &englishCatalogue()
{
    static const QHash<QString, QString> english = loadCatalogue(QStringLiteral("en"));
    return english;
}

// Texts put together elsewhere in English; %1.. stand for the variable parts, which are looked up as well ("receiving", "open").
const char *const kStatusTemplates[] = {
    "Decoder: %1",
    "waiting for WEFAX APT start",
    "waiting for next WEFAX APT start",
    "APT start detected",
    "auto-start enabled",
    "auto-start disabled",
    "manual/free-run",
    "live tone tracking enabled",
    "live tone tracking disabled",
    "tone-range band-pass enabled",
    "tone-range band-pass disabled",
    "safety maximum %1 received lines",
    "end-of-signal completion %1",
    "end-of-signal timeout %1 s",
    "auto tones %1-%2 Hz, confidence %3",
    "invalid WEFAX tone range",
    "WEFAX phase fallback, free-running",
    "WEFAX phase locked at %1 px",
    "new WEFAX image - first received line",
    "new WEFAX image - %1",
    "WEFAX image complete - %1",
    "WEFAX receiving line %1",
    "acquiring WEFAX line sync %1/%2",
    "WEFAX sync stripe locked at %1 px, confidence %2",
    "WEFAX sync stripe not found, using free-running phase",
    "WEFAX input backlog trimmed",
    "WEFAX %1 LPM, %2-%3 Hz, %4, tone tracking %5, band-pass %6, stop detector %7",
    "waiting",
    "phasing",
    "receiving",
    "SSTV VIS: %1 — receiving new image",
    "SSTV sync phase not stable yet, confidence %1",
    "SSTV %1 complete",
    "RTTY: squelch closed, waiting for mark/space tones",
    "RTTY: %1 baud, mark %2 Hz, space %3 Hz, squelch %4, tone %5%, conf %6%, good/bad %7/%8, chars %9",
    "open",
    "closed",
    "enabled",
    "disabled",
    "%1: unlocked, waiting for carrier/Costas/Varicode",
    "%1: tone %2 Hz, AFC %3 Hz, sym %4 baud, BW %5 Hz, %6, lock %7%, SNR %8, chars %9, bad %10",
    "MFSK16: waiting for standard Varicode/FEC signal",
    "MFSK32 legacy experimental receiver: not fldigi-compatible yet",
    "MFSK16 fldigi-core: center %1, FEC/Varicode chars %2, confidence %3, bad %4",
    "%1 legacy experimental: center %2, confidence %3, chars %4, bad %5",
    "CW %1 RX: %2 · carrier scanner active",
    "Neural R13 (experimental)",
    "%1: %2 Hz, %3 col/s, waiting for signal",
    "Hell variant: %1",
    "FSK-105 RX: center %1 Hz, shift %2 Hz, %3 col/s, row %4, column %5, S/N %6",
    "Feld Hell RX: %1 Hz, %2 col/s, paper row %3, column %4, S/N %5",
    "Q65 averages cleared.",
    "Q65 period skipped: incomplete or discontinuous UTC audio window.",
    "MSK144 period skipped: incomplete or discontinuous UTC audio window.",
    "MSK144 decode skipped: previous period still decoding in worker thread.",
    "MSK144 period decoded: %1 s, %2 attempts, %3 message(s)%4",
    "MSK144 RX: %1 s period, %2, RX %3 Hz, F Tol ±%4",
    "%1 RX: native, %2 s, %3, RX %4 Hz, DF tol ±%5",
    "%1 native period: %2/%3 s, %4 decode(s), avg %5/%6",
    "JS8 %1 RX: %2 s periods, depth %3, all speeds",
    "JS8 %1 RX: %2 s periods, depth %3",
    "JS8 period skipped: audio started too late in the period.",
    "JS8 decode backlog full: period skipped.",
    "%1 RX: waiting for first slot audio",
    "%1 RX: Unified adaptive FT decoder enabled",
    "%1 RX: post-TX guard active until next UTC slot",
    "%1 live decode %2: slot %3 queued",
    "%1 live decode gate: slot %2, %3 candidate(s), %4 decode(s), %5 ms",
    "%1 live decode boundary: slot %2, %3 candidate(s), added %4 extra decode(s), %5 ms",
    "%1 RX %2: %3 candidate(s), %4 decode(s), %5 ms in slot %6",
    "no valid frequency returned",
    "no detailed error returned",
    "unexpected reply",
    "server reply is not JSON - check the URL (many servers need /index.php at the end)",
    "refused: plain http would send the API key unencrypted over the internet - use https",
    "no station profiles for this API key",
    "no reply from server",
    "server error HTTP %1",
    "cty.csv download rejected: unexpected size %1 bytes",
    "cty.csv download could not be stored temporarily",
    "cty.csv download rejected: %1 entities, version '%2' (incomplete or not a cty.csv)",
    "cty.csv download is older (%1) than the data in use (%2); kept the current file",
    "cty.csv is up to date (version %1, %2 entities)",
    "cty.csv could not be saved to %1: %2",
    "cty.csv saved to %1 but could not be reloaded",
    "cty.csv updated to version %1 (%2 entities, was %3)",
    "cty.csv download aborted: larger than 8 MB",
    "cty.csv download failed: %1",
    "cty.csv download rejected: not served over HTTPS"
};

struct StatusTemplate { QString source; QRegularExpression pattern; QVector<int> order; int literal = 0; };

const QVector<StatusTemplate> &statusTemplates()
{
    static const QVector<StatusTemplate> templates = [] {
        QVector<StatusTemplate> list;
        static const QRegularExpression place(QStringLiteral("%(\\d{1,2})"));
        for (const char *text : kStatusTemplates) {
            StatusTemplate t;
            t.source = QString::fromUtf8(text);
            QString pattern;
            qsizetype from = 0;
            for (auto it = place.globalMatch(t.source); it.hasNext();) {
                const auto m = it.next();
                pattern += QRegularExpression::escape(t.source.mid(from, m.capturedStart() - from)) + QStringLiteral("(.*?)");
                t.order.append(m.captured(1).toInt());
                t.literal += int(m.capturedStart() - from);
                from = m.capturedEnd();
            }
            pattern += QRegularExpression::escape(t.source.mid(from));
            t.literal += int(t.source.size() - from);
            t.pattern = QRegularExpression(QStringLiteral("^%1$").arg(pattern), QRegularExpression::DotMatchesEverythingOption);
            list.append(t);
        }
        // The template with the most fixed text describes a message best.
        std::stable_sort(list.begin(), list.end(), [](const StatusTemplate &a, const StatusTemplate &b) { return a.literal > b.literal; });
        return list;
    }();
    return templates;
}

// Qt's own dialogs and standard buttons (translations/qt_<lang>.ini, tools/qt_text_i18n.py).
class QtTextTranslator : public QTranslator
{
public:
    void load(const QString &language)
    {
        m_texts.clear();
        QFile file(QStringLiteral(":/translations/qt_%1.ini").arg(language));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        QTextStream stream(&file);
        while (!stream.atEnd()) {
            QString line = stream.readLine();
            const int eq = line.indexOf(QLatin1Char('='));
            if (line.startsWith(QLatin1Char('#')) || eq <= 0) continue;
            line.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
            const int at = line.indexOf(QLatin1Char('='));
            m_texts.insert(line.left(at), line.mid(at + 1));
        }
    }
    bool isEmpty() const override { return m_texts.isEmpty(); }
    QString translate(const char *context, const char *source, const char *, int) const override
    {
        return m_texts.value(QString::fromUtf8(context) + QLatin1Char('|') + QString::fromUtf8(source));
    }

private:
    QHash<QString, QString> m_texts;
};

void installQtTexts(const QString &language)
{
    QCoreApplication *app = QCoreApplication::instance();
    if (app == nullptr || QThread::currentThread() != app->thread()) return;
    static QString installed = QStringLiteral("en");
    if (installed == language) return;
    installed = language;
    static QtTextTranslator *translator = new QtTextTranslator;   // lives until the program ends
    QCoreApplication::removeTranslator(translator);
    translator->load(language);
    if (!translator->isEmpty()) QCoreApplication::installTranslator(translator);
}

} // namespace

namespace M3I18n {

QString translateSourceUnbranded(const QString &prefix, const QString &source);
QString fromEnglish(const QString &source);

void setLanguageCode(const QString &languageCode)
{
    QString code = languageCode.trimmed().toLower();
    if (code.isEmpty()) {
        code = QStringLiteral("en");
    }
    if (code.startsWith(QStringLiteral("it"))) code = QStringLiteral("it");
    else if (code.startsWith(QStringLiteral("fr"))) code = QStringLiteral("fr");
    else if (code.startsWith(QStringLiteral("de"))) code = QStringLiteral("de");
    else if (code.startsWith(QStringLiteral("no")) || code.startsWith(QStringLiteral("nb")) || code.startsWith(QStringLiteral("nn"))) code = QStringLiteral("no");
    else if (code.startsWith(QStringLiteral("cs")) || code.startsWith(QStringLiteral("cz"))) code = QStringLiteral("cs");
    else code = QStringLiteral("en");

    g_languageCode = code;
    g_translations.clear();
    g_reverse.clear();
    installQtTexts(code);

    QFile file(QStringLiteral(":/translations/ui_%1.ini").arg(code));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    while (!stream.atEnd()) {
        QString line = stream.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char('['))) {
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        QString value = line.mid(eq + 1).trimmed();
        value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
        g_translations.insert(key, ProductName::brand(value));
    }
}

QString languageCode()
{
    return g_languageCode;
}

QString translate(const QString &key, const QString &fallback)
{
    const auto it = g_translations.constFind(key);
    return it != g_translations.constEnd() ? it.value() : ProductName::brand(fallback);
}

QString translateSource(const QString &prefix, const QString &source)
{
    const QString trimmed = source.trimmed();
    if (trimmed.isEmpty()) {
        return source;
    }
    return ProductName::brand(translateSourceUnbranded(prefix, source));
}

QString translateSourceUnbranded(const QString &prefix, const QString &source)
{
    const QString trimmed = source.trimmed();
    // Symbols only ("-", "+"): nothing to translate (key would be "empty").
    if (std::none_of(trimmed.cbegin(), trimmed.cend(), [](QChar c) { return c.isLetterOrNumber(); }))
        return source;

    const QString normalized = normalizeSourceKey(source);
    if (g_translations.contains(trimmed)) {
        return g_translations.value(trimmed);
    }
    const QString generatedKey = prefix + QStringLiteral(".") + normalized;
    const bool otherText = englishValue(normalized) != trimmed && englishValue(generatedKey) == trimmed;
    if (!otherText && englishValue(normalized) != trimmed) {   // "Export..." is not "Export"
        const QString exact = fromEnglish(trimmed);
        if (exact != trimmed) return exact;
    }
    if (!otherText && g_translations.contains(normalized)) {
        return g_translations.value(normalized);
    }

    const QString translated = g_translations.value(generatedKey, QString());
    if (!translated.isEmpty() && !looksLikeBadGeneratedValue(translated, normalized, source)) {
        return translated;
    }

    return fromEnglish(source);
}

QString text(const QString &source)
{
    return translateSource(QStringLiteral("text"), source);
}

QString placeholder(const QString &source)
{
    return translateSource(QStringLiteral("placeholder"), source);
}

QString fromEnglish(const QString &source)
{
    const QString trimmed = source.trimmed();
    if (trimmed.isEmpty() || g_languageCode == QStringLiteral("en")) return source;
    static const QHash<QString, QString> englishReverse = [] {
        QHash<QString, QString> reverse;
        const QHash<QString, QString> &english = englishCatalogue();
        for (auto it = english.cbegin(); it != english.cend(); ++it)
            if (!reverse.contains(it.value().trimmed())) reverse.insert(it.value().trimmed(), it.key());
        return reverse;
    }();
    const auto key = englishReverse.constFind(trimmed);
    if (key == englishReverse.constEnd()) return source;
    const auto value = g_translations.constFind(key.value());
    return value == g_translations.constEnd() || value.value().trimmed().isEmpty() ? source : value.value();
}

QString sourceText(const QString &displayed)
{
    const QString trimmed = displayed.trimmed();
    if (trimmed.isEmpty() || g_languageCode == QStringLiteral("en")) return displayed;
    const QHash<QString, QString> &english = englishCatalogue();
    if (g_reverse.isEmpty()) {
        for (auto it = g_translations.cbegin(); it != g_translations.cend(); ++it)
            if (!g_reverse.contains(it.value().trimmed())) g_reverse.insert(it.value().trimmed(), it.key());
    }
    const auto key = g_reverse.constFind(trimmed);
    if (key == g_reverse.constEnd()) return displayed;
    const QString source = english.value(key.value());
    return source.isEmpty() ? displayed : source;
}

QString englishValue(const QString &key)
{
    return englishCatalogue().value(key).trimmed();
}

QString status(const QString &english)
{
    if (g_languageCode == QStringLiteral("en") || english.trimmed().isEmpty()) return english;
    const QString whole = text(english);
    if (whole != english) return whole;
    for (const StatusTemplate &t : statusTemplates()) {
        if (t.order.isEmpty()) continue;   // exact texts are done above
        const auto m = t.pattern.match(english);
        if (!m.hasMatch()) continue;
        const QString out = text(t.source);
        static const QRegularExpression letters(QStringLiteral("[a-z]{4}"));   // numbers and units stay
        QHash<int, QString> parts;
        for (int i = 0; i < t.order.size(); ++i) {
            const QString part = m.captured(i + 1);
            parts.insert(t.order.at(i), part.size() == english.size() || !part.contains(letters) ? part : status(part));
        }
        static const QRegularExpression place(QStringLiteral("%(\\d{1,2})"));
        QString filled;
        qsizetype from = 0;
        for (auto it = place.globalMatch(out); it.hasNext();) {
            const auto p = it.next();
            filled += out.mid(from, p.capturedStart() - from) + parts.value(p.captured(1).toInt());
            from = p.capturedEnd();
        }
        return filled + out.mid(from);
    }
    return english;
}

} // namespace M3I18n
