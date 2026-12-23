# An Laserdome mitwirken

Ob du einen Darstellungsfehler meldest, ein Rätsel kniffliger machst oder
das Spiel auf ein anderes System portierst, dein Beitrag ist willkommen.
Bitte beachte den [Verhaltenskodex](CODE_OF_CONDUCT.md).

## Einen Fehler melden

Beschreibe in einem Issue, was du getan hast, was du erwartet hast und
was tatsächlich passiert ist. Besonders hilfreich sind diese Angaben:

- Betriebssystem, Terminalprogramm und Fenstergröße in Spalten und Zeilen
- Startstufe, Level und die zuletzt gedrückten Tasten
- Bei Darstellungsfehlern die Ausgabe von `echo "$TERM"` und `stty size`

Die Labyrinthe entstehen zufällig. Wenn der Laser falsch abbiegt, mach
vor dem nächsten Zug einen Screenshot mit sichtbarem Strahl und Spiegeln.
Blende private Informationen aus.

## Eine Änderung entwickeln

Erstelle einen Fork, klone ihn und wechsle im Terminal ins Projektverzeichnis.
Unter macOS genügen die Xcode Command Line Tools. ncurses ist bereits dabei.

```sh
git switch -c mein-beitrag
make run
```

- [laserdome.c](laserdome.c) enthält Generator, Strahlsimulation, Anzeige,
  Tastatursteuerung und Selbsttests.
- [scores.h](scores.h) enthält Namenseingabe, Punktewertung und Top 10.
- Das [Makefile](Makefile) baut das Spiel mit C11 und ncurses.

Für einen Testlauf mit einer eigenen, leeren Rangliste kannst du nach dem
Bauen das Home-Verzeichnis nur für diesen Aufruf ändern.

```sh
HOME="$(mktemp -d)" ./laserdome
```

## Vor dem Pull Request

1. Führe `make test` aus. Ergänze bei Änderungen der Spielregeln möglichst
   einen passenden Test in der Funktion `test()`.
2. Prüfe bei Änderungen an der Anzeige das kleinste unterstützte Fenster
   (62 × 22) und die Ansicht mit großem Schriftzug (ab 28 Zeilen).
3. Aktualisiere die [README](README.md), falls sich Tasten, Regeln oder
   Voraussetzungen ändern. Prüfe mit `git diff --check` auf Leerzeichenfehler.
4. Beschreibe im Pull Request, was sich beim Spielen ändert und wie du es
   getestet hast. Hänge bei sichtbaren Änderungen gern einen Screenshot an.

Reiche nur Beiträge ein, die du unter der [MIT-Lizenz](LICENSE) des Projekts
bereitstellen darfst.
