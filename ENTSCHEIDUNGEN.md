# Entscheidungen

Plan und Stand stehen in den Issues auf Gitea. Hier steht, was dauerhaft gilt.

## Grundsätze

- Akonadi bleibt die Quelle der Wahrheit: jede Änderung an Aufgaben läuft über Akonadi-Jobs, das
  Widget hält nur einen optimistischen Cache. Keine eigene Aufgabendatenbank, keine
  Offline-Warteschlange, die den Prozess überlebt.
- Nicht Teil von 1.0: Markdown-Notizen, binäre Anhänge, eigenes Login, Theme-Engine neben Plasma,
  freie Pixelabstände, CalDAV ohne Akonadi, Flatpak.
- VTODO und VEVENT werden nicht zu einem Objekt verschmolzen.
- Ein manueller Nextcloud/Merkuro-Rundlauf blockiert kein Release; stattdessen automatische Tests
  und dokumentierte Grenzen.

## Spalte und Reihenfolge: `KURRENT/COLUMN`

Eigene Felder liegen im Namensraum `KURRENT` (wie `KURRENT/LIST`). Fremde `X-*` bleiben beim Lesen
und Schreiben erhalten. `KURRENT/COLUMN` ist optional (Slug wie `backlog`, `doing`, `done`; leer:
berechnete Spalte), andere Clients ignorieren es.

| Produkt | Spalte und Reihenfolge | Folge für Kurrent |
|---|---|---|
| Nextcloud Tasks | nur Standard-VTODO, keine Board-Spalten | `KURRENT/COLUMN` statt `CATEGORIES` zu überladen |
| Nextcloud Deck | eigenes Modell, Stapel nicht im VTODO | kein Deck-Abgleich |
| Tasks.org | `X-APPLE-SORT-ORDER`, reicht `X-*` durch | Reihenfolge bleibt lokal (`kanbanManualOrder` in `kurrentrc`), das Apple-Feld schreibt Kurrent nicht |
| elementary, ownCloud Tasks | `X-APPLE-SORT-ORDER` | ebenso |
| Planix | Spalte in eigener Datenbank | Spalten wandern nicht, berechnete bleiben Standard |
| Apple Reminders | proprietär | nicht auf eigene Felder verlassen |

## Terminalprogramm

- Gleiche Logik und Stores wie das Widget (`kurrentcore`), kein zweites Aufgabenmodell, keine eigenen
  Funktionen.
- Braucht ein laufendes Akonadi; Server ohne Sitzung werden nicht unterstützt.
- Eigene Binärdatei, nicht im Store-Paket.
- Reines ANSI (`tui/terminal.*`), keine TUI-Bibliothek.
