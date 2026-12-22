// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProfileNoticeDialog.h"

#include "utils/OperatingProfile.h"
#include "utils/RuntimeI18n.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <memory>

namespace M3ProfileNotice {
namespace {
QString uiText(const char *key, const char *fallback)
{
    return M3I18n::translate(QString::fromLatin1(key), QString::fromUtf8(fallback));
}
} // namespace

QDialog *create(QWidget *parent)
{
    if (M3Profile::isStandard()) return nullptr;
    const bool emcomm = M3Profile::isEmcomm();
    auto *dialog = new QDialog(parent);
    dialog->setObjectName(emcomm ? QStringLiteral("emcommNotice") : QStringLiteral("cbNotice"));
    dialog->setWindowTitle(emcomm ? uiText("emcomm_mode", "EMCOMM mode") : uiText("cb_mode", "CB mode"));
    // Fixed colours: the warning reads the same in every theme.
    if (emcomm)
        dialog->setStyleSheet(QStringLiteral("QDialog { background-color: #ff9800; } QLabel { color: #000000; background: transparent; }"
                                             "QPushButton { color: #000000; background-color: #ffe0b2; border: 1px solid #5d3a00; padding: 6px 14px; }"
                                             "QPushButton:focus { border: 2px solid #000000; }"));
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(24, 20, 24, 18);
    layout->setSpacing(14);
    auto *title = new QLabel(dialog->windowTitle(), dialog);
    // B 22.12.: clearly larger than the interface font, and bold.
    const auto enlarged = [dialog](double factor, bool bold) {
        QFont font = dialog->font();
        if (font.pointSizeF() > 0) font.setPointSizeF(font.pointSizeF() * factor);
        else font.setPixelSize(qRound(font.pixelSize() * factor));
        font.setBold(bold);
        return font;
    };
    title->setFont(enlarged(2.0, true));
    layout->addWidget(title);
    auto *text = new QLabel(emcomm
        ? uiText("emcomm_notice", "This mode allows transmitting on all frequencies. Use it only for emergency and disaster communications.\n\nAutomatic transmissions are switched off. Changes to the settings are not saved.")
        : uiText("cb_notice", "CB mode: data transmissions and especially beacons are regulated differently in every country and are not allowed everywhere. You are responsible for how you use m³."), dialog);
    text->setObjectName(QStringLiteral("profileNoticeText"));
    text->setWordWrap(true);
    text->setFont(enlarged(1.5, true));
    text->setFixedWidth(780);
    text->setMinimumHeight(text->heightForWidth(780));   // the whole text, whatever the language
    layout->addWidget(text);
    auto *buttons = new QDialogButtonBox(dialog);
    QPushButton *ok = buttons->addButton(uiText("profile_notice_confirm", "Understood, start"), QDialogButtonBox::AcceptRole);
    ok->setObjectName(QStringLiteral("profileNoticeConfirm"));
    QPushButton *cancel = buttons->addButton(uiText("profile_notice_cancel", "Quit"), QDialogButtonBox::RejectRole);
    cancel->setObjectName(QStringLiteral("profileNoticeCancel"));
    ok->setFont(enlarged(1.25, false));
    cancel->setFont(enlarged(1.25, false));
    ok->setAutoDefault(false);
    cancel->setDefault(true);   // Enter alone never confirms
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    layout->addWidget(buttons);
    return dialog;
}

bool confirm()
{
    std::unique_ptr<QDialog> dialog(create());
    return dialog == nullptr || dialog->exec() == QDialog::Accepted;
}

} // namespace M3ProfileNotice
