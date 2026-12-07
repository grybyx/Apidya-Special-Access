ApidyaAccess 0.2.1 – Accessibility mod for Apidya' Special
=========================================================

New in version 0.2.1
- The extra bar is now found through the game's HUD; the selection is announced.
- Indestructible obstacles no longer count as boss or target. The false "Boss" announcement in the middle of a stage is gone.
- Boss announced only once per boss, even if it has several parts. F5 tells the boss's energy.
- More precise locator: measured from the centre of the bee to the centre of the enemy. The target no longer jumps between two enemies.
- Edge tone now on all four edges (left and right in stereo). F5 also says left or right.
- Questions ending with a question mark are read without an extra full stop.
- License is now GPL-3.0 (like the GitHub repository).

New in version 0.2.0
- Aids in stages (mod menu, Orientation in stages, everything can be switched off):
  - Enemy locator: a tone comes from the nearest enemy ahead. Right means ahead, left behind. Higher means above you, lower below. Faster means closer.
  - Line of fire: when the enemy is level with you the tone becomes bright and hard. Shoot now.
  - Boss: low locator tone and the announcement "Boss".
  - Collision warning: noise when an enemy or bullet is very close (high = from above, low = from below).
  - Power-up guide tone to the nearest flower, three rising tones when collected.
  - Extra bar: announces the selected extra when a flower moves the selection on.
  - Tone at the screen edges, "Hit" when you lose a life.
  - F5 or L3 in a stage: position (top, middle, bottom), number of enemies and power-ups, boss, extra selection, score.
- Assists (off by default): invulnerable (the game's godmode), wall collision off, game speed 50 to 100 percent (experimental).
- Selectable speech output: SAPI voices, OneCore voices or screen reader (NVDA, JAWS and others, also braille), via the Prism library.
- Save slots are read one by one ("Save slot 2 of 3: STAGE 1-1, Normal, lives 5, continues 10").
- The mod menu appears once at the next start because it has new entries.

New in version 0.1.2
- Menus and texts were not found: the game draws its whole picture through an off-screen buffer, so the menus are not attached to the visible scene tree. The mod now finds these hidden parts itself.
- Diagnostics now read game objects in pieces (the stage inventory was empty).

New in version 0.1.1
- Fixed: the game window was not detected, so the mod stayed silent in the game (no menus, no texts, F keys without effect).
- The setup window now closes as soon as the game starts.

New in version 0.1.0 (first test version)
- Spoken game menus: title menu, options, gameplay, controls, pause, save slots and dialogs, with value, position and a click when moving.
- Screen texts are read (for example continue, game over, high scores, story texts).
- Announcement when a stage starts, with scene, world and stage, plus a start tone.
- Mod menu with all switches, shown before the game on first start.
- Diagnostics for the next step: the mod looks for the player, enemies, power-ups and the extra bar in the game and writes them to the log.


Installation
------------
1. Open the game folder: in Steam right-click Apidya' Special, Manage, Browse local files. apidya.exe is there.
2. Extract this ZIP into that folder. Afterwards it contains:
   - dinput8.dll (next to apidya.exe)
   - the folder ApidyaAccess with ApidyaAccessSpeech.exe
   - this guide and ApidyaAccess_Daten_sammeln.bat (data collector)
3. Start the game from Steam as usual.

On first start a small setup window with the spoken mod menu appears before the game. Only "Save" (or F11 or Start) starts the game.

Uninstall: delete dinput8.dll and the ApidyaAccess folder from the game folder.


Keys in the game
----------------
Ctrl (alone)      Stop speech (note: Ctrl is also single shot in the game; can be switched off in the mod menu)
F10               Stop speech
F9                Repeat last announcement
F2                Read the screen (all texts)
F3                Repeat the current menu selection
F4                Key help
F5                Status: in a stage position, enemies, power-ups, boss, extra selection and score
F7 / Shift+F7     Speech rate faster / slower
F11               Open the mod menu (the game is paused while it is open)
F12               Write a marker to the log (when something is odd)
Ctrl+F12          Marker with a full dump of the screen (for development)

Controller (can be changed in the mod menu)
Hold View              Open the mod menu (a short press still goes to the game)
L3 (press left stick)  Read the game's display
R3 (press right stick) Repeat last announcement
LB+RB together         Stop speech (off by default)
PlayStation names: View = Share/Create, LB/RB = L1/R1, L3/R3 = press sticks.


Mod menu
--------
Keyboard: Up/Down chooses, Left/Right changes, Enter or Space toggles or opens, F1 explains the entry, Backspace goes back, F11 saves and closes.
Controller: D-pad or left stick chooses and changes, A toggles, Y explains, B goes back, Start saves and closes.

Submenus: Language and voice (with speech output SAPI, OneCore or screen reader), Reading, Orientation in stages, Assists, Tones and volume (with "Play all tones"), Controller, Advanced. Then Donation, Accessibility Mods by Grybyx, Save and Discard.

The mod language follows the game language automatically (German or English), with a matching voice. A separate SAPI voice can be chosen for each language.


Tones in stages
---------------
All tones can be heard in the mod menu under Tones and volume, "Play all tones".
- Enemy locator: soft tone, side = ahead (right) or behind (left), higher = enemy above you, faster = closer.
- Bright hard tone: enemy level with you, shoot.
- Low tone: boss.
- Noise: collision danger, dodge.
- Two bright tones: flower or power-up; three rising tones: collected.
- Two-tone and name: new selection in the extra bar.
- Short noise: screen edge top (high), bottom (low), left or right (side).
- Long falling tone: hit.

Speech output
-------------
In the mod menu under Language and voice you can choose the speech output:
- SAPI voices (default, ApidyaAccessSpeech.exe),
- Windows OneCore voices,
- Screen reader: the mod speaks through NVDA, JAWS or another running screen reader (also braille). The screen reader then sets voice and rate.
OneCore and screen reader use the Prism library (ApidyaAccess\prism.dll, ApidyaAccessSpeech64.exe). If Prism finds no screen reader, a voice speaks via Prism; if Prism does not work at all, the mod goes back to SAPI.

Notes on the game
-----------------
- Recommendation: switch on Auto Extra Selection in the game's Gameplay menu. The game then picks extras for you and you do not have to watch the extra bar.
- The Gameplay menu also has difficulty (down to Training), game speed, lives and checkpoints.
- The game narrates the story itself (in English). The mod also reads the on-screen text; this can be switched off under Reading.
- No game setting needs to be changed for the mod.


If something does not work
--------------------------
Double-click ApidyaAccess_Daten_sammeln.bat in the game folder. It puts a ZIP file with date and time on your desktop (logs, settings, game log). Please send that ZIP, ideally with one sentence about what happened and when.

The mod's files are in the ApidyaAccess folder (settings ApidyaAccess.ini, log ApidyaAccess.log, subfolder Protokolle). If the game folder is read-only, they are in %LOCALAPPDATA%\ApidyaAccess.


Links
-----
Donation: https://buymeacoffee.com/blindretrogamer/
Accessibility Mods by Grybyx: https://github.com/grybyx/
Apidya' Special on Steam: https://store.steampowered.com/app/3956980/


License
-------
ApidyaAccess is licensed under the GNU General Public License version 3 (ApidyaAccess\LICENSE.txt). Source code: https://github.com/grybyx/Apidya-Special-Access
The speech server is written in Go. Prism (prism.dll) is licensed under MPL-2.0 (https://github.com/ethindp/prism). Licenses in ApidyaAccess\THIRD_PARTY_NOTICES.txt and ApidyaAccess\licenses\.
Apidya' Special belongs to its rights holders. The mod does not change any game files.
