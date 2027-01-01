#include "utils/RuntimeI18n.h"
#include <QCoreApplication>
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    M3I18n::setLanguageCode("it");
    bool ok = M3I18n::text("Track Moon / EME") == QStringLiteral("Segui Luna / EME");
    ok &= M3I18n::text("User / QTH / Macros") == QStringLiteral("Utente / QTH / Macro");
    ok &= M3I18n::text("Display / FT colours") == QStringLiteral("Aspetto / colori FT");
    std::cout << (ok ? "PASS" : "FAIL") << " translated labels containing slash\n";
    // Live language switch: a caption shown in German leads back to its
    // English source, so it can be translated into the next language.
    M3I18n::setLanguageCode("de");
    const bool back = M3I18n::sourceText(QStringLiteral("Dekodieren")) == QStringLiteral("Decode") &&
                      M3I18n::sourceText(QStringLiteral("DO3BOX")) == QStringLiteral("DO3BOX");
    std::cout << (back ? "PASS" : "FAIL") << " source text of a translated caption\n";
    // ... and an English source known only as a keyed value finds its way back.
    // (An English text used by one key only, so the mapping is unambiguous.)
    const bool forth = M3I18n::fromEnglish(QStringLiteral("JS8 automatic operation")) == QStringLiteral("JS8-Automatik") &&
                       M3I18n::text(QStringLiteral("JS8 automatic operation")) == QStringLiteral("JS8-Automatik");
    std::cout << (forth ? "PASS" : "FAIL") << " keyed caption from its English source\n";
    ok &= forth;
    const bool symbols = M3I18n::text(QStringLiteral("-")) == QStringLiteral("-") &&
                         M3I18n::text(QStringLiteral("+")) == QStringLiteral("+");
    std::cout << (symbols ? "PASS" : "FAIL") << " symbol-only captions stay unchanged\n";
    ok &= symbols;
    ok &= back;
    // P-69: the key "period" is the TX/RX slot, the logbook's "Period" is another text with the same normalized key.
    const bool keys = M3I18n::text(QStringLiteral("Period")) == QStringLiteral("Zeitraum") &&
                      M3I18n::translate(QStringLiteral("period"), QStringLiteral("Slot")) == QStringLiteral("Slot");
    std::cout << (keys ? "PASS" : "FAIL") << " two texts with the same normalized key\n";
    // Status texts put together in English: words are translated, values stay, unknown texts stay whole.
    const QString fax = M3I18n::status(QStringLiteral("Decoder: WEFAX 120 LPM, 1500-2300 Hz, receiving, tone tracking ON, band-pass OFF, stop detector ON"));
    const bool status = fax == QStringLiteral("Decoder: WEFAX 120 LPM, 1500-2300 Hz, empfängt, Tonnachführung ON, Bandpass OFF, Enderkennung ON") &&
                        M3I18n::status(QStringLiteral("server error HTTP 502")) == QStringLiteral("Serverfehler HTTP 502") &&
                        M3I18n::status(QStringLiteral("Something %1 else 42")) == QStringLiteral("Something %1 else 42");
    std::cout << (status ? "PASS" : "FAIL") << " status texts: " << fax.toStdString() << "\n";
    const bool qt = QCoreApplication::translate("QColorDialog", "&Basic colors") == QStringLiteral("Grundfar&ben") &&
                    QCoreApplication::translate("QPlatformTheme", "Close") == QStringLiteral("Schließen");
    M3I18n::setLanguageCode("no");
    const bool norwegian = QCoreApplication::translate("QPlatformTheme", "&Yes") == QStringLiteral("&Ja");
    M3I18n::setLanguageCode("en");
    const bool english = QCoreApplication::translate("QPlatformTheme", "&Yes") == QStringLiteral("&Yes");
    std::cout << (qt && norwegian && english ? "PASS" : "FAIL") << " texts of Qt dialogs follow the language\n";
    ok &= keys && status && qt && norwegian && english;
    return ok ? 0 : 1;
}
