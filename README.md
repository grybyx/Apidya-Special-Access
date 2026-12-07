# ApidyaAccess – Accessibility mod for Apidya' Special

[English](#english) · [Deutsch](#deutsch)

<a id="english"></a>
## English

ApidyaAccess makes **Apidya' Special** playable for blind and visually impaired players: spoken menus and screen texts, audio cues for enemies, bosses and power-ups, and optional assists for easier play.

### The game

[Apidya' Special on Steam](https://store.steampowered.com/app/3956980/)

Apidya' Special is a pixel remake of the 1992 Amiga shoot 'em up Apidya, made by the original team and published by ININ. You fly as a bee through five themed worlds with up to five stages each, 20 bosses and hidden stages. The remake offers widescreen or the original 4:3 look, remixed music by Chris Hülsbeck, adjustable difficulty and local co-op. Languages: English and German.

### Features

- Spoken menus via SAPI, OneCore or your screen reader (NVDA, JAWS and others, also braille, through [Prism](https://github.com/ethindp/prism)). The mod's language and voice follow the game language (German or English).
- All menus with value, position and click tone; save slots one by one; dialogs, screen texts, scene and stage announcements.
- Orientation in stages (everything can be switched off):
  - Enemy locator: a tone from the nearest enemy ahead. Stereo = ahead or behind, pitch = above or below, speed = distance.
  - Line of fire: a bright, hard tone when an enemy is level with you.
  - Boss tone and announcement, collision warning, guide tone to power-up flowers, chime when collected.
  - Extra bar: the selected extra is announced.
  - Screen edge tones, "Hit" when you lose a life.
  - F5 / L3: status (position, enemies, power-ups, boss and its energy, extra selection).
- Assists (off by default): invulnerable, wall collision off, game speed 50–100 %.
- Mod menu with all options: shown before the game on first start, then with F11 or by holding View on the controller.

### Installation

1. In Steam: right-click Apidya' Special → Manage → Browse local files.
2. Download [ApidyaAccess_0.2.1.zip](https://github.com/grybyx/Apidya-Special-Access/raw/main/download/ApidyaAccess_0.2.1.zip) (also under [Releases](https://github.com/grybyx/Apidya-Special-Access/releases)) and extract it into that folder (`dinput8.dll` next to `apidya.exe`, plus the `ApidyaAccess` folder).
3. Start the game. The spoken mod menu appears first; "Save" starts the game.

Uninstall: delete `dinput8.dll` and the `ApidyaAccess` folder. The mod does not change any game files.

### Keys

| Key | Function |
| --- | --- |
| F11 / hold View | Mod menu |
| F5 / L3 | Status |
| F9 / R3 | Repeat last announcement |
| F10 or Ctrl | Stop speech |
| F2 | Read the screen |
| F3 | Repeat menu selection |
| F4 | Key help |
| F7 / Shift+F7 | Speech rate |
| F12 | Marker in the log |

Full guide: `ApidyaAccess_README.txt` in the download.

### Feedback

If something does not work, run `ApidyaAccess_Daten_sammeln.bat` in the game folder and send the ZIP it puts on your desktop.

### Building

Built without Visual Studio: clang/lld 18+ (freestanding, `--target=x86_64-pc-windows-msvc`), llvm-dlltool and Go 1.24. Run `./build.sh`, then `PRISM=<extracted prism-windows-x64 v0.18.4> ./package.sh <version>`.

### License

GPL-3.0 (see `LICENSE`). Prism is licensed under MPL-2.0; see `dist_src/THIRD_PARTY_NOTICES.txt`. Apidya' Special belongs to its rights holders.

Accessibility Mods by Grybyx · [Donation](https://buymeacoffee.com/blindretrogamer/)

---

<a id="deutsch"></a>
## Deutsch

ApidyaAccess macht **Apidya' Special** für blinde und sehbehinderte Spieler spielbar: gesprochene Menüs und Bildschirmtexte, Töne für Gegner, Bosse und Extras sowie zuschaltbare Erleichterungen.

### Das Spiel

[Apidya' Special auf Steam](https://store.steampowered.com/app/3956980/)

Apidya' Special ist ein Pixel-Remake des Amiga-Shoot-'em-ups Apidya von 1992, entwickelt vom Originalteam und veröffentlicht von ININ. Als Biene fliegst du durch fünf Welten mit bis zu fünf Leveln, 20 Bossen und versteckten Stufen. Das Remake bietet Breitbild oder die originale 4:3-Ansicht, neu abgemischte Musik von Chris Hülsbeck, einstellbaren Schwierigkeitsgrad und lokalen Koop. Sprachen: Englisch und Deutsch.

### Funktionen

- Gesprochene Menüs über SAPI, OneCore oder deinen Screenreader (NVDA, JAWS und andere, auch Braille, über [Prism](https://github.com/ethindp/prism)). Sprache und Stimme des Mods folgen der Spielsprache (Deutsch oder Englisch).
- Alle Menüs mit Wert, Position und Klickton; Spielstände einzeln; Rückfragen, Bildschirmtexte, Szenen- und Levelansagen.
- Orientierung im Level (alles abschaltbar):
  - Gegner-Peilung: Ein Ton kommt vom nächsten Gegner vor dir. Stereo = vor oder hinter dir, Tonhöhe = über oder unter dir, Tempo = Entfernung.
  - Schusslinie: heller, harter Ton, wenn ein Gegner auf deiner Höhe ist.
  - Boss-Ton und Ansage, Kollisionswarnung, Leitton zu Extra-Blumen, Klang beim Einsammeln.
  - Extraleiste: Das gewählte Extra wird angesagt.
  - Töne an den Bildschirmrändern, „Getroffen“ beim Verlust eines Lebens.
  - F5 / L3: Status (Position, Gegner, Extras, Boss und seine Energie, Extra-Auswahl).
- Erleichterungen (standardmäßig aus): unverwundbar, Wandkollision aus, Spielgeschwindigkeit 50–100 %.
- Mod-Menü mit allen Einstellungen: beim ersten Start vor dem Spiel, danach mit F11 oder Ansicht-Taste lange drücken.

### Installation

1. In Steam: Rechtsklick auf Apidya' Special → Verwalten → Lokale Dateien durchsuchen.
2. [ApidyaAccess_0.2.1.zip](https://github.com/grybyx/Apidya-Special-Access/raw/main/download/ApidyaAccess_0.2.1.zip) herunterladen (auch unter [Releases](https://github.com/grybyx/Apidya-Special-Access/releases)) und in diesen Ordner entpacken (`dinput8.dll` neben `apidya.exe`, dazu der Ordner `ApidyaAccess`).
3. Spiel starten. Zuerst erscheint das gesprochene Mod-Menü; „Speichern“ startet das Spiel.

Deinstallation: `dinput8.dll` und den Ordner `ApidyaAccess` löschen. Der Mod verändert keine Spieldateien.

### Tasten

| Taste | Funktion |
| --- | --- |
| F11 / Ansicht lange | Mod-Menü |
| F5 / L3 | Status |
| F9 / R3 | Letzte Ansage wiederholen |
| F10 oder Strg | Sprache stoppen |
| F2 | Bildschirm vorlesen |
| F3 | Menüauswahl wiederholen |
| F4 | Tastenhilfe |
| F7 / Umschalt+F7 | Sprechtempo |
| F12 | Markierung im Protokoll |

Vollständige Anleitung: `ApidyaAccess_LIESMICH.txt` im Download.

### Rückmeldung

Wenn etwas nicht funktioniert, `ApidyaAccess_Daten_sammeln.bat` im Spielordner starten und die ZIP-Datei vom Desktop schicken.

### Bauen

Ohne Visual Studio: clang/lld 18+ (freistehend, `--target=x86_64-pc-windows-msvc`), llvm-dlltool und Go 1.24. `./build.sh` ausführen, danach `PRISM=<entpacktes prism-windows-x64 v0.18.4> ./package.sh <version>`.

### Lizenz

GPL-3.0 (siehe `LICENSE`). Prism steht unter der MPL-2.0, siehe `dist_src/THIRD_PARTY_NOTICES.txt`. Apidya' Special gehört seinen Rechteinhabern.

Accessibility Mods by Grybyx · [Spende](https://buymeacoffee.com/blindretrogamer/)
