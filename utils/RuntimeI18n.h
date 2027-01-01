#ifndef M3_RUNTIMEI18N_H
#define M3_RUNTIMEI18N_H

#include <QString>

namespace M3I18n {

void setLanguageCode(const QString &languageCode);
QString languageCode();
QString translate(const QString &key, const QString &fallback);
QString translateSource(const QString &prefix, const QString &source);
QString text(const QString &source);
QString placeholder(const QString &source);
/// English source of a text shown in the current language (reverse lookup
/// over the loaded translation, then the English catalogue).  The live
/// language switch captures captions once; texts set with uiText() in another
/// language would otherwise be kept as their own "source" and never change.
/// Returns the text unchanged when it is not a known translation.
QString sourceText(const QString &displayed);
/// Current-language text for an English source that is only known as the
/// value of a translation key (uiText("key", "English")): English catalogue
/// value -> key -> current translation.  Returns the source unchanged when
/// nothing matches.  The counterpart of sourceText().
QString fromEnglish(const QString &source);
/// English value of a key; empty when there is no such key.  Two different texts can share a normalized key ("Period" of the
/// logbook and the key "period" = Slot): only a key with this English text is the right one.
QString englishValue(const QString &key);
/// A status or error text that a decoder, the network or the country file has put together in English ("RTTY: 45 baud, mark ..."),
/// for the display.  The English original stays in the runlog.  Unknown texts are returned unchanged.
QString status(const QString &english);

} // namespace M3I18n

#endif // M3_RUNTIMEI18N_H
