# MakeWay · Autobahnverkehr in GTA VI

[**Version 1.0.1 herunterladen (ZIP)**](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/download/v1.0.1/MakeWay-1.0.1-VODKA.zip) · [Nur ASI](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/download/v1.0.1/MakeWay.asi) · [Versionshinweise](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/tag/v1.0.1)

[Installation](#installation) · [Screenshot](#screenshot-aus-dem-spiel) · [Bebilderte Kurzanleitung auf Englisch](../assets/MakeWay-Guide.jpg) · [English](../README.md) · [Français](Francais.md)

![Motorrad neben einem weißen Auto auf der Autobahn](../assets/MakeWay-Cover.jpg)

**Halte die Hupe gedrückt, um die Fahrzeuge vor dir um Platz zu bitten.** MakeWay nutzt im Story-Modus von GTA 6 die normale Hupe deines Autos oder Motorrads. Der Hupton bleibt gleich. Du brauchst keine zusätzliche Taste. Es gibt weder ein neues Menü noch Sirene oder Blaulicht.

## Unterwegs

| Situation | Verhalten |
| --- | --- |
| Du hupst auf der Autobahn. | Solange die Hupe ertönt, fordert MakeWay Vorrang für dein Fahrzeug an. Das geht auch im Stau. |
| Du löst mit derselben Taste Nitro aus. | Boost allein löst keine Anfrage aus. MakeWay prüft bei jedem Spielschritt, ob du mit deinem eigenen Fahrzeug hupst. |
| Du lässt los oder der Hupton endet. | Beim nächsten Spielschritt endet die Anfrage. Andere Fahrer können einen begonnenen Spurwechsel noch abschließen. |
| Du hupst auf einer Stadtstraße. | Die Hupe funktioniert wie gewohnt, unabhängig vom Tempo oder der Anzahl der Spuren. |

**Das Spiel entscheidet, wer ausweicht.** MakeWay lenkt keine fremden Fahrzeuge. Eine Lücke kann klein bleiben oder ganz ausbleiben. Das Spiel muss beide Enden des Straßenabschnitts als Highway kennzeichnen. Position, Höhe und Fahrtrichtung müssen dazu passen. An Ausfahrten, auf Straßen unter einer Brücke oder bei fehlenden Straßendaten bleibt die Anfrage unter Umständen aus.

Wenn du die Autobahn oder den Fahrersitz verlässt, das Fahrzeug wechselst oder das Spiel den Fokus verliert, endet die laufende Anfrage. Bei aktiver Sirene oder bereits bestehendem Vorrang greift MakeWay nicht ein.

## Screenshot aus dem Spiel

![Ein Motorrad neben einem weißen Auto am Mittelstreifen einer von Palmen gesäumten Autobahn](../assets/screenshots/MakeWay-Motorcycle-Highway.jpg)

*Mit dem Motorrad auf der Autobahn im Story-Modus von GTA VI. MakeWay blendet keine eigene Anzeige ein. Ob die Fahrer reagieren, siehst du am Verkehr vor dir.*

## Installation

**GTA VI Story-Modus 1.0.2.1** für Windows x64 (Build 1794606036). Nur Einzelspieler. Verwende genau eine ViceHook-Variante.

1. Schließe das Spiel und entpacke die ZIP-Datei.
2. Kopiere `MakeWay.asi` und `MakeWay.ini` zusammen in **einen** Ordner.
   - **VISE mit ViceHook-Brücke** — nutze `plugins` neben der EXE des Runners. Das gilt auch für VODKA Continued mit VISE. Bei LarpMoreBetter ist es meist `bin\plugins`.
   - **Eigenständiges ViceHook** bei VODKA, larp oder einem kompatiblen Runner — aktiviere native Mods und nutze den aktiven `mods`-Ordner mit `ViceHook.dll`.
3. Behalte beim Update deine INI. Starte das Spiel neu und lade den Story-Modus. Halte auf einer Autobahn die Hupe gedrückt, wenn die anderen Fahrzeuge Platz zum Ausweichen haben.

**Ladefehler 1114 oder 126?** Prüfe, ob der gewählte Loader ViceHook bereitstellt und die ASI nur einmal installiert ist. Prüfe nach dem Neustart `Vise.log` bei VISE oder `ViceHook.log` bei eigenständigem ViceHook.

**Beim Update** kannst du nur `MakeWay.asi` ersetzen, um deine Einstellungen zu behalten. Die einzelne ASI ist bytegleich mit der im ZIP. Fehlt die INI, nutzt MakeWay die Standardwerte, ohne eine Datei anzulegen. Zum Anpassen kannst du [MakeWay.ini](../src/MakeWay.ini) aus dem ZIP oder dem Quellcode übernehmen.

## Einstellungen

Bearbeite `MakeWay.ini` bei geschlossenem Spiel. Die Änderungen gelten beim nächsten Start.

```ini
[MakeWay]
Enabled=1
TrafficPriority=1
Diagnostics=0
```

- `Enabled=0` schaltet MakeWay ab.
- `TrafficPriority=0` lässt die Hupe überall wie im Grundspiel funktionieren.
- `Diagnostics=1` protokolliert zusätzlich eine inaktive Hupe und meldet abgelehnte Straßenprüfungen häufiger.

## Prüfung und Deinstallation

Suche in `Vise.log` oder `ViceHook.log` nach `MakeWay 1.0.1: ready`. Bei Problemen prüfe den Spielbuild, die beiden Schalter in der INI und den Ablageort der Dateien. Starte das Spiel nach einem Austausch der ASI neu.

- `driver horn inactive` bedeutet, dass MakeWay keine aktive Fahrerhupe erkannt hat. Das ist bei reinem Boost zu erwarten.
- `ordinary road or exit` weist auf einen ungeeigneten Abschnitt hin. Versuche es auf der Hauptfahrbahn abseits einer Ausfahrt.
- `highway priority on, AI flag confirmed` bestätigt, dass das Spiel die Anfrage angenommen hat. Ob Fahrer ausweichen, siehst du am Verkehr vor dir.
- `priority off` nennt Dauer und Grund für das Ende der Anfrage.

Zum Entfernen beendest du das Spiel und löschst nur `MakeWay.asi` und `MakeWay.ini`.

## Quellen und Hinweise

Eine unabhängige Mod von **banane-dev**. Titelbild und Anleitung kombinieren Spielaufnahmen mit KI-generierten Symbolen. Spiel, Launcher und Loader sind separat erforderlich. [Quellen und Lizenzhinweise](../NOTICES.txt)
