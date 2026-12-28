// Standard FT messages for non-standard calls follow WSJT-X genStdMsgs():
// a plain "II4GCLB DO3BOX JO30" packs as truncated free text "II4GCLB DO3BO"
// and "DL/N0PNG DO3BOX JO30" silently loses the prefix.
#include "modems/ft8/FtStandardMessageSet.h"
#include <iostream>

int main()
{
    bool ok = true;
    auto check = [&](bool condition, const char *name) {
        std::cout << (condition ? "PASS " : "FAIL ") << name << '\n';
        ok = condition && ok;
    };
    auto set = [](const char *my, const char *dx) {
        FtStandardMessageSet::Inputs in;
        in.myCall = QString::fromLatin1(my); in.myGrid = QStringLiteral("JO30");
        in.dxCall = QString::fromLatin1(dx); in.report = QStringLiteral("-12");
        return FtStandardMessageSet(in).messages();
    };
    check(FtStandardMessageSet::isStandardCall("G4XEE") && FtStandardMessageSet::isStandardCall("K1ABC/P") &&
          FtStandardMessageSet::isStandardCall("DO3BOX") &&
          !FtStandardMessageSet::isStandardCall("II4GCLB") && !FtStandardMessageSet::isStandardCall("DL/N0PNG") &&
          !FtStandardMessageSet::isStandardCall("PA/DO3BOX"), "WSJT-X stdCall");
    check(set("DO3BOX", "G4XEE") == QStringList{"CQ DO3BOX JO30", "G4XEE DO3BOX JO30", "G4XEE DO3BOX -12",
                                                "G4XEE DO3BOX R-12", "G4XEE DO3BOX RR73", "G4XEE DO3BOX 73"},
          "standard calls unchanged");
    check(set("DO3BOX", "II4GCLB") == QStringList{"CQ DO3BOX JO30", "<II4GCLB> DO3BOX JO30", "<II4GCLB> DO3BOX -12",
                                                  "<II4GCLB> DO3BOX R-12", "II4GCLB <DO3BOX> RR73", "II4GCLB <DO3BOX> 73"},
          "non-standard DX call hashed (WSJT-X)");
    check(set("DO3BOX", "DL/N0PNG").at(1) == QStringLiteral("<DL/N0PNG> DO3BOX JO30"), "prefixed DX call hashed");
    check(set("PA/DO3BOX", "G4XEE") == QStringList{"CQ PA/DO3BOX", "<G4XEE> PA/DO3BOX", "G4XEE <PA/DO3BOX> -12",
                                                   "G4XEE <PA/DO3BOX> R-12", "<G4XEE> PA/DO3BOX RR73", "<G4XEE> PA/DO3BOX 73"},
          "non-standard own call (WSJT-X)");
    // P-67: any destination for the CQ.
    auto cq = [](const char *my, const char *target) {
        FtStandardMessageSet::Inputs in;
        in.myCall = QString::fromLatin1(my); in.myGrid = QStringLiteral("JO30"); in.cqTarget = QString::fromLatin1(target);
        return FtStandardMessageSet(in).message(0);
    };
    using Form = FtStandardMessageSet::CqForm;
    check(cq("DO3BOX", "pa") == "CQ PA DO3BOX JO30" && cq("DO3BOX/P", "DL") == "CQ DL DO3BOX/P JO30", "destination of letters: standard message");
    check(cq("DO3BOX", "4X") == "CQ 4X DO3BOX" && cq("DL75WAU", "DL") == "CQ DL DL75WAU", "free text without locator");
    check(cq("DO3BOX", "3DA0") == "CQ DO3BOX JO30" && cq("II4GCLB", "TEST") == "CQ II4GCLB" && cq("DO3BOX", "290") == "CQ DO3BOX JO30", "does not fit or no destination: general CQ");
    check(FtStandardMessageSet::cqForm("EA8", "DO3BOX") == Form::FreeText && FtStandardMessageSet::cqForm("3DA0", "DO3BOX") == Form::TooLong &&
          FtStandardMessageSet::cqForm("ABCDE", "DO3BOX") == Form::Invalid && FtStandardMessageSet::cqForm("", "DO3BOX") == Form::General, "forms");
    return ok ? 0 : 1;
}
