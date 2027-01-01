#!/usr/bin/env python3
"""Texts of Qt's own dialogs and standard buttons (colour, file and print dialog, Yes/No, context menus).

m3 brings these translations itself (translations/qt_<lang>.ini, read by utils/QtTextTranslator.cpp), so they are the same in every
package and also exist for Norwegian Bokmål, which Qt does not ship. de/fr/it/cs come from Qt's own catalogues qtbase_<lang>.qm:

    python3 tools/qt_text_i18n.py <Qt folder, e.g. ~/Qt/6.12.1/gcc_64>
"""
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

CONTEXTS = ('QPlatformTheme', 'QDialogButtonBox', 'QGnomeTheme', 'QCocoaTheme', 'QColorDialog', 'QFileDialog', 'QFileSystemModel',
            'QMessageBox', 'QInputDialog', 'QProgressDialog', 'QWizard', 'QLineEdit', 'QWidgetTextControl', 'QAbstractSpinBox',
            'QScrollBar', 'QTabBar', 'QPrintDialog', 'QPrintWidget', 'QPrintSettingsOutput', 'QPrintPropertiesWidget',
            'QPageSetupWidget')
# Designer placeholders, units and samples that stay as they are.
UNCHANGED = {'...', 'Form', 'CC', 'DD', 'in', 'mm', 'pt', 'P̸', 'Pica (P̸)', 'Didot (DD)', 'Cicero (CC)', 'Alt+Left', 'Alt+Up',
             'Alt+Right', '1 (1x1)', '2 (2x1)', '4 (2x2)', '6 (2x3)', '9 (3x3)', '16 (4x4)', '&HTML:', 'OK', '&OK', 'Computer'}
NORWEGIAN = {
    '&No': '&Nei', '&Yes': '&Ja', 'Help': 'Hjelp', 'Open': 'Åpne', 'Save': 'Lagre', 'Abort': 'Avbryt', 'Apply': 'Bruk', 'Close': 'Lukk',
    'Reset': 'Tilbakestill', 'Retry': 'Prøv igjen', 'Restore Defaults': 'Gjenopprett standard', 'Cancel': 'Avbryt', 'Ignore': 'Ignorer',
    'N&o to All': 'N&ei til alle', 'Save All': 'Lagre alle', 'Discard': 'Forkast', 'Yes to &All': 'Ja til &alle', '&Save': '&Lagre',
    '&Close': 'L&ukk', 'Close without Saving': 'Lukk uten å lagre', '&Cancel': '&Avbryt', "Don't Save": 'Ikke lagre',
    '&Red:': '&Rød:', '&Sat:': '&Metning:', '&Val:': '&Lysstyrke:', 'Hu&e:': '&Fargetone:', 'Select Color': 'Velg farge',
    '&Add to Custom Colors': 'Legg til i &egne farger', 'Bl&ue:': '&Blå:', '&Pick Screen Color': 'Velg farge fra &skjermen',
    'Cursor at %1, %2\nPress ESC to cancel': 'Peker ved %1, %2\nTrykk ESC for å avbryte', '&Green:': '&Grønn:',
    '&Basic colors': '&Grunnfarger', '&Custom colors': 'Eg&ne farger', 'A&lpha channel:': 'A&lfakanal:',
    'Back': 'Tilbake', 'Files of &type:': 'Fil&type:', '&Open': '&Åpne', 'Files': 'Filer', 'Show ': 'Vis ',
    "'%1' is write protected.\nDo you want to delete it anyway?": '«%1» er skrivebeskyttet.\nVil du slette den likevel?',
    "Are you sure you want to delete '%1'?": 'Vil du virkelig slette «%1»?', 'List of places and bookmarks': 'Steder og bokmerker',
    'File &name:': 'Fil&navn:', 'Delete': 'Slett', 'New Folder': 'Ny mappe', 'Parent Directory': 'Overordnet mappe',
    '&New Folder': '&Ny mappe', 'Remove': 'Fjern', '&Look in:': 'Søk &i:', 'Create a New Folder': 'Opprett ny mappe',
    'Find Directory': 'Finn mappe', 'Show &hidden files': 'Vis s&kjulte filer', 'Save As': 'Lagre som',
    '%1\nDirectory not found.\nPlease verify the correct directory name was given.': '%1\nMappen finnes ikke.\nKontroller navnet på mappen.',
    'Sidebar': 'Sidefelt', 'List View': 'Listevisning', '&Choose': '&Velg', '&Delete': '&Slett', 'All files (*)': 'Alle filer (*)',
    'All Files (*)': 'Alle filer (*)', 'Directories': 'Mapper', '&Rename': '&Gi nytt navn',
    'Could not delete directory.': 'Mappen kunne ikke slettes.', 'Directory:': 'Mappe:',
    '%1 already exists.\nDo you want to replace it?': '%1 finnes allerede.\nVil du erstatte den?', 'Forward': 'Fremover',
    'Go forward': 'Gå fremover', 'Go to the parent directory': 'Gå til overordnet mappe', 'Recent Places': 'Nylig brukte steder',
    'Go back': 'Gå tilbake', 'Change to detail view mode': 'Bytt til detaljvisning', 'Create New Folder': 'Opprett ny mappe',
    'Detail View': 'Detaljvisning', '%1\nFile not found.\nPlease verify the correct file name was given.': '%1\nFilen finnes ikke.\nKontroller filnavnet.',
    'Change to list view mode': 'Bytt til listevisning', 'Kind': 'Slag', 'Name': 'Navn', 'Size': 'Størrelse', 'Type': 'Type',
    'My Computer': 'Min datamaskin', 'Date Modified': 'Endringsdato', 'Show Details...': 'Vis detaljer...', 'Hide Details...': 'Skjul detaljer...',
    'About Qt': 'Om Qt', 'Enter a value:': 'Skriv inn en verdi:', 'Done': 'Ferdig', '&Help': '&Hjelp', '&Next': '&Neste', 'Commit': 'Utfør',
    'Continue': 'Fortsett', '&Finish': '&Fullfør', '&Next >': '&Neste >', 'Go Back': 'Gå tilbake', '< &Back': '< &Tilbake',
    'Cu&t': 'Klipp &ut', '&Copy': '&Kopier', '&Redo': '&Gjør om', '&Undo': '&Angre', '&Paste': '&Lim inn', 'Select All': 'Velg alt',
    'Copy &Link Location': 'Kopier &lenkeadresse', 'Step &down': 'Et trinn &ned', '&Step up': 'Et trinn &opp', '&Select All': '&Velg alt',
    'Top': 'Øverst', 'Scroll down': 'Rull ned', 'Scroll here': 'Rull hit', 'Scroll left': 'Rull til venstre', 'Bottom': 'Nederst',
    'Page up': 'En side opp', 'Page right': 'En side til høyre', 'Scroll up': 'Rull opp', 'Scroll right': 'Rull til høyre',
    'Left edge': 'Venstre kant', 'Page down': 'En side ned', 'Page left': 'En side til venstre', 'Right edge': 'Høyre kant',
    'Scroll Left': 'Rull til venstre', 'Scroll Right': 'Rull til høyre',
    'Even Pages': 'Partallssider', 'Print': 'Skriv ut', '&Options <<': '&Valg <<', '&Options >>': '&Valg >>',
    'Left to Right, Top to Bottom': 'Fra venstre til høyre, ovenfra og ned', 'Right to Left, Bottom to Top': 'Fra høyre til venstre, nedenfra og opp',
    'Write PDF file': 'Skriv PDF-fil', '&Print': '&Skriv ut',
    "Options 'Pages Per Sheet' and 'Page Set' cannot be used together.\nPlease turn one of those options off.":
        '«Sider per ark» og «Sidesett» kan ikke brukes sammen.\nSlå av ett av valgene.',
    '%1 already exists.\nDo you want to overwrite it?': '%1 finnes allerede.\nVil du overskrive den?',
    'Left to Right, Bottom to Top': 'Fra venstre til høyre, nedenfra og opp', 'Odd Pages': 'Oddetallssider', 'Local file': 'Lokal fil',
    'There are conflicts in duplex settings. Do you want to fix them?': 'Innstillingene for tosidig utskrift er i konflikt. Vil du rette dem?',
    'Print to File (PDF)': 'Skriv til fil (PDF)', 'Print To File ...': 'Skriv til fil ...', 'Invalid Pages Definition': 'Ugyldig sideangivelse',
    "%1 does not follow the correct syntax. Please use ',' to separate ranges and pages, '-' to define ranges and make sure ranges do not intersect with each other.":
        '%1 er ikke skrevet riktig. Skill områder og sider med komma, angi områder med bindestrek, og pass på at områdene ikke overlapper.',
    'Right to Left, Top to Bottom': 'Fra høyre til venstre, ovenfra og ned', 'Bottom to Top, Left to Right': 'Nedenfra og opp, fra venstre til høyre',
    "The 'From' value cannot be greater than the 'To' value.": '«Fra» kan ikke være større enn «Til».', 'All Pages': 'Alle sider',
    'Duplex Settings Conflicts': 'Konflikt i tosidig utskrift', '%1 is a directory.\nPlease choose a different file name.': '%1 er en mappe.\nVelg et annet filnavn.',
    'File %1 is not writable.\nPlease choose a different file name.': 'Filen %1 er ikke skrivbar.\nVelg et annet filnavn.',
    'Bottom to Top, Right to Left': 'Nedenfra og opp, fra høyre til venstre', 'Top to Bottom, Left to Right': 'Ovenfra og ned, fra venstre til høyre',
    'Top to Bottom, Right to Left': 'Ovenfra og ned, fra høyre til venstre',
    'Type:': 'Type:', '&Name:': '&Navn:', 'Output &file:': 'Utdata&fil:', 'P&roperties': '&Egenskaper', 'Preview': 'Forhåndsvisning',
    'Printer': 'Skriver', 'Location:': 'Plassering:', 'to': 'til', 'Off': 'Av', 'Color': 'Farge', 'Print all': 'Skriv ut alt', 'Pages': 'Sider',
    'Current Page': 'Gjeldende side', 'Selection': 'Utvalg', 'Copies': 'Kopier', 'Print range': 'Utskriftsområde', 'Color Mode': 'Fargemodus',
    'Options': 'Valg', 'Page &Set:': 'Side&sett:', 'Output Settings': 'Utdatainnstillinger', 'Reverse': 'Omvendt', 'Grayscale': 'Gråtoner',
    'Collate': 'Sorter', 'Copies:': 'Kopier:', 'Short side binding': 'Bla på kortsiden', 'Pages from': 'Sider fra',
    'Specify pages or ranges separated by commas. Ranges are specified by two numbers separated by a hyphen. E.g: 3,5-7,9 prints pages 3, 5, 6, 7 and 9.':
        'Angi sider eller områder atskilt med komma. Et område er to tall med bindestrek. Eksempel: 3,5-7,9 skriver ut side 3, 5, 6, 7 og 9.',
    'Double Sided Printing': 'Tosidig utskrift', 'Long side binding': 'Bla på langsiden', 'Page': 'Side',
    'There are conflicts in some options. Please fix them.': 'Noen valg er i konflikt. Rett dem.', 'Advanced': 'Avansert',
    'bottom margin': 'nedre marg', 'Paper': 'Papir', 'Paper source:': 'Papirkilde:', 'right margin': 'høyre marg', 'Pages &per sheet:': 'Sider &per ark:',
    'Margins': 'Marger', 'Custom': 'Egendefinert', 'Landscape': 'Liggende', 'Page Layout': 'Sideoppsett', 'Width:': 'Bredde:',
    'Orientation': 'Papirretning', 'Portrait': 'Stående', 'top margin': 'øvre marg', 'left margin': 'venstre marg', 'Page size:': 'Sidestørrelse:',
    'Reverse portrait': 'Omvendt stående', 'Page &order:': 'Side&rekkefølge:', 'Millimeters (mm)': 'Millimeter (mm)', 'Points (pt)': 'Punkter (pt)',
    'Inches (in)': 'Tommer (in)', 'Reverse landscape': 'Omvendt liggende', 'Height:': 'Høyde:',
}
# Missing in Qt's own catalogues.
SYNTAX = "%1 does not follow the correct syntax. Please use ',' to separate ranges and pages, '-' to define ranges and make sure ranges do not intersect with each other."
RANGES = 'Specify pages or ranges separated by commas. Ranges are specified by two numbers separated by a hyphen. E.g: 3,5-7,9 prints pages 3, 5, 6, 7 and 9.'
COMPLETION = {
    'fr': {'&Look in:': 'Chercher &dans :', 'Files of &type:': '&Type de fichiers :', 'Page &Set:': '&Jeu de pages :', 'Page &order:': '&Ordre des pages :',
           'Pages &per sheet:': 'Pages &par feuille :'},
    'it': {'&Look in:': '&Cerca in:', 'Files of &type:': '&Tipo di file:', SYNTAX: '%1 non è scritto correttamente. Separa intervalli e pagine con la virgola, indica gli intervalli con il trattino e non sovrapporli.',
           'Duplex Settings Conflicts': 'Conflitto nella stampa fronte-retro', 'Invalid Pages Definition': 'Indicazione delle pagine non valida',
           'There are conflicts in duplex settings. Do you want to fix them?': 'Le impostazioni fronte-retro sono in conflitto. Vuoi correggerle?',
           'Double Sided Printing': 'Stampa fronte-retro', 'Long side binding': 'Rilegatura sul lato lungo', 'Off': 'Disattivata', 'Page &Set:': '&Gruppo di pagine:',
           'Pages': 'Pagine', 'Short side binding': 'Rilegatura sul lato corto', RANGES: 'Indica pagine o intervalli separati da virgole. Un intervallo è formato da due numeri uniti da un trattino. Esempio: 3,5-7,9 stampa le pagine 3, 5, 6, 7 e 9.',
           'Advanced': 'Avanzate', 'There are conflicts in some options. Please fix them.': 'Alcune opzioni sono in conflitto. Correggile.',
           'Page &order:': '&Ordine delle pagine:', 'Pages &per sheet:': 'Pagine &per foglio:'},
    'cs': {'&Look in:': 'H&ledat v:', 'Files of &type:': '&Typ souborů:', SYNTAX: '%1 nemá správný zápis. Rozsahy a stránky oddělujte čárkou, rozsahy zapisujte se spojovníkem a dbejte, aby se nepřekrývaly.',
           'Duplex Settings Conflicts': 'Rozpor v oboustranném tisku', 'Invalid Pages Definition': 'Neplatné určení stránek',
           'There are conflicts in duplex settings. Do you want to fix them?': 'Nastavení oboustranného tisku si odporují. Chcete je opravit?',
           'Double Sided Printing': 'Oboustranný tisk', 'Long side binding': 'Vazba na delší straně', 'Off': 'Vypnuto', 'Page &Set:': '&Sada stránek:',
           'Pages': 'Stránky', 'Short side binding': 'Vazba na kratší straně', RANGES: 'Zadejte stránky nebo rozsahy oddělené čárkami. Rozsah tvoří dvě čísla se spojovníkem. Příklad: 3,5-7,9 vytiskne stránky 3, 5, 6, 7 a 9.',
           'Advanced': 'Rozšířené', 'There are conflicts in some options. Please fix them.': 'Některé volby si odporují. Opravte je prosím.',
           'Page &order:': 'Pořadí &stránek:', 'Pages &per sheet:': 'Stránek &na list:'},
}
ROOT = Path(__file__).resolve().parents[1]


def catalogue(qt, lang):
    with tempfile.TemporaryDirectory() as folder:
        ts = Path(folder) / 'qt.ts'
        subprocess.run([str(qt / 'bin/lconvert'), '-i', str(qt / f'translations/qtbase_{lang}.qm'), '-of', 'ts', '-o', str(ts)], check=True)
        root = ET.parse(ts).getroot()
    out = {}
    for context in root.findall('context'):
        name = context.findtext('name')
        if name in CONTEXTS:
            for message in context.findall('message'):
                source = message.findtext('source')
                if source and not source.startswith('<') and source not in UNCHANGED:
                    out[(name, source)] = ''.join(message.find('translation').itertext())
    return out


def write(lang, table):
    def esc(text):
        return text.replace('\n', '\\n')
    with open(ROOT / f'translations/qt_{lang}.ini', 'w', encoding='utf-8', newline='\n') as f:
        f.write(f'# Qt dialog texts {lang}; generated by tools/qt_text_i18n.py\n')
        for (context, source), value in table.items():
            f.write(f'{context}|{esc(source)}={esc(value)}\n')


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    qt = Path(sys.argv[1]).expanduser()
    german = catalogue(qt, 'de')
    keys = sorted(german, key=lambda k: (CONTEXTS.index(k[0]), k[1]))
    for lang in ('de', 'fr', 'it', 'cs'):
        table = catalogue(qt, lang)
        for key in keys:
            if not table.get(key, '').strip() and key[1] in COMPLETION.get(lang, {}):
                table[key] = COMPLETION[lang][key[1]]
        missing = [k for k in keys if not table.get(k, '').strip()]
        print(lang, len(keys), 'missing', missing)
        write(lang, {k: table[k] for k in keys if k not in missing})
    missing = [k for k in keys if k[1] not in NORWEGIAN]
    print('no', len(keys), 'missing', missing)
    write('no', {k: NORWEGIAN[k[1]] for k in keys if k not in missing})


if __name__ == '__main__':
    main()
