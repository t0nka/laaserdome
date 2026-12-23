# LASERDOME

[![Lizenz: MIT](https://img.shields.io/badge/Lizenz-MIT-00d7d7?style=flat-square)](LICENSE)

**Ein Laser. Drei Spiegel. Schaffst du den ersten Treffer?**

```text
+---------------------------------------+
| >---------\     |             O       |
|           |     |             |       |
|   +---+   |     +---------+   |   +---+
|       |   |               |   |       |
+---+   |   \-------------------/   |   |
|       |           |               |   |
+-------+-----------+---------------+---+

  LEVEL 01     SPIEGEL 03/03     +300 PTS
```

Laserdome ist ein ASCII-Rätselspiel fürs macOS-Terminal. Du siehst das
Labyrinth von oben, setzt Spiegel in die Gänge und feuerst den Laser ab.
Er trifft die Wand? Folge der roten Spur bis zur letzten falschen Abbiegung.
Er trifft das Ziel? Im nächsten Level brauchst du einen Spiegel mehr.

## Losspielen

Im Projektverzeichnis genügt ein Befehl, um das Spiel zu bauen und zu starten.

```sh
make run
```

Du brauchst die **Xcode Command Line Tools** und ein Terminal mit mindestens
**62 Spalten und 22 Zeilen**. Falls die Werkzeuge fehlen, installierst du sie
mit `xcode-select --install`. Die Terminalbibliothek ncurses bringt macOS mit.

Beim nächsten Mal startest du direkt mit `./laserdome`. Für den großen
ASCII-Schriftzug ziehst du das Fenster auf mindestens 28 Zeilen auf.

## Der erste Schuss

1. **Gib deinen Namen ein.** Du hast 1–12 Zeichen aus `A–Z`, `0–9`, `-` und
   `_`. Kleinbuchstaben werden automatisch großgeschrieben.
2. **Wähle mit ← oder → die Startstufe** und drücke **Enter**.
3. **Folge dem Sender `>` nach rechts.** Setze mit der **Leertaste** einen
   Spiegel dort, wo der Strahl abbiegen soll. Ein zweiter Druck dreht ihn.
4. **Drücke Enter zum Feuern.** Triffst du das grüne `O`, geht es mit
   **Enter** ins nächste Labyrinth.

> **Spiegeltrick** · Kommt der Strahl von links, lenkt ihn `/` nach oben
> und `\` nach unten. Du kannst beide Zeichen direkt auf der Tastatur eingeben.

## Wie weit kommst du?

Jedes Labyrinth wird neu erzeugt. Du bekommst genau so viele Spiegel,
wie du für die Lösung brauchst. Nach jedem Treffer steigt die Zahl um
eins. Ab 16 Spiegeln bleibt sie konstant, die Wege wechseln weiter.

| Startstufe | Level 1 | Level 5 | 16 Spiegel ab |
| :--- | ---: | ---: | ---: |
| Leicht | 3 | 7 | Level 14 |
| **Normal** · Standard | 7 | 11 | Level 10 |
| Schwer | 11 | 15 | Level 6 |

## Tasten

| Taste | Aktion |
| :--- | :--- |
| Pfeiltasten oder `WASD` | Fadenkreuz bewegen, auch über Wände hinweg |
| Leertaste | Spiegel setzen oder drehen |
| `/` oder `\` | Spiegel direkt ausrichten |
| `X` oder Rücktaste | Spiegel entfernen |
| Enter | Feuern oder nach einem Treffer weiterspielen |
| `H` | Zur nächsten fehlenden oder falschen Spiegelposition springen und die Ausrichtung anzeigen |
| `R` | Alle Spiegel entfernen. Fehlschüsse und Tipps zählen weiter |
| `N` | Ungelöstes Labyrinth ohne Punkte durch ein neues auf demselben Level ersetzen |
| `T` | Top 10 öffnen oder schließen |
| `P` in den Top 10 | Lauf beenden und zur Namenseingabe wechseln |
| `Q` | Spiel beenden |
| Esc bei der Namenseingabe | Spiel beenden |

## Jagd auf die Top 10

Jeder benötigte Spiegel bringt **100 Punkte**. Ein Fehlschuss kostet
**50 Punkte**, ein angezeigter Spiegeltipp **100 Punkte**. Für ein gelöstes
Labyrinth bekommst du immer mindestens 100 Punkte.

```text
  NORMAL   /   LEVEL 01
  --------------------------
  7 Spiegel          +   700
  1 Fehlschuss       -    50
  1 Tipp             -   100
  --------------------------
  TREFFER                550 PTS
```

Die Punkte sammeln sich über deinen gesamten Lauf. Alle Startstufen
teilen sich eine Rangliste. Pro Name zählt der beste Lauf. Nach jedem
Treffer speichert Laserdome die Top 10 lokal in `~/.laserdome-scores`.

## Unter der Haube

[laserdome.c](laserdome.c) erzeugt das Labyrinth als Baum. Dadurch gibt
es vom Sender zum Ziel genau einen direkten Weg. Der Generator zählt die
Kurven auf diesem Weg und wählt ein Ziel, das zum Spiegelbudget des Levels
passt. [scores.h](scores.h) verwaltet Namen, Punkte und die lokale Rangliste.

```sh
make test
```

Der Selbsttest prüft Punkte, Rangfolge und Schwierigkeitsverlauf.
Dann feuert er in **1.000 zufälligen Labyrinthen** den Laser ab. Für jedes
prüft er, ob die vorgesehene Lösung trifft und ob der Schuss scheitert,
wenn jeweils ein benötigter Spiegel fehlt.

## Mitspielen und mitbauen

Du hast einen Fehler entdeckt, eine Idee für einen Spielmodus oder einen
Port für ein anderes Terminal? In der [Anleitung für Mitwirkende](CONTRIBUTING.md)
steht, wie du Fehler meldest, Änderungen testest und einen Pull Request
vorbereitest. Für die Zusammenarbeit gilt unser [Verhaltenskodex](CODE_OF_CONDUCT.md).

## Lizenz

Laserdome steht unter der [MIT-Lizenz](LICENSE). Du darfst das Spiel
verändern, weitergeben und kommerziell nutzen. Behalte den Copyright-
und Lizenzhinweis bei, wenn du Kopien oder wesentliche Teile weitergibst.
