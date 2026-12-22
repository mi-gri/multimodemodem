// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Notice at every start with --cb or --emcomm (B 22.12.2026, P-51). It must be confirmed; otherwise the program ends.
class QDialog;
class QWidget;

namespace M3ProfileNotice {

QDialog *create(QWidget *parent = nullptr);   // the notice of the active profile (nullptr: Standard)
bool confirm();                               // shows it; true without a notice or when confirmed

} // namespace M3ProfileNotice
