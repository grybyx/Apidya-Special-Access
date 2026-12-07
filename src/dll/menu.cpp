// Gesprochenes Mod-Menue (modal) und Erststart-Fenster.
#include "mod.h"

HWND g_setupWnd;
static bool g_open;
bool modmenu_open() { return g_open; }

enum EType { E_SUB, E_TOGGLE, E_NUM, E_CHOICE, E_VOICE, E_ACTION, E_BACK };
enum Act { A_NONE, A_DONATE, A_GRYBYX, A_SAVE, A_DISCARD, A_TONETEST };
struct Entry {
    EType type;
    const char* de; const char* en;
    const char* hde; const char* hen;
    int* val; int mn, mx, step;
    const char* const* choicesDe; const char* const* choicesEn; int nChoices;
    int sub;      // Untermenue-Index bei E_SUB
    int act;      // Aktion bei E_ACTION
    int sample;   // Ton zum Vorspielen (-1 keiner)
    const char* unitDe; const char* unitEn;
};
struct Page { const char* de; const char* en; Entry e[16]; int n; };

static const char* const LANG_DE_[] = {"Automatisch (wie das Spiel)", "Deutsch", "Englisch"};
static const char* const LANG_EN_[] = {"Automatic (same as the game)", "German", "English"};
static const char* const OUT_DE[] = {"SAPI-Stimmen (32 Bit)", "OneCore-Stimmen (Prism)", "Screenreader (Prism: NVDA, JAWS und andere)"};
static const char* const OUT_EN[] = {"SAPI voices (32 bit)", "OneCore voices (Prism)", "Screen reader (Prism: NVDA, JAWS and others)"};
static const char* const PADMENU_DE[] = {"aus", "Ansicht lange halten", "L3 und R3 zusammen"};
static const char* const PADMENU_EN[] = {"off", "hold View", "L3 and R3 together"};

static Page P[8];
static int g_nPages;
static int g_voiceDummy;

static Entry mk(EType t, const char* de, const char* en, const char* hde, const char* hen) {
    Entry e; memset(&e, 0, sizeof(e));
    e.type = t; e.de = de; e.en = en; e.hde = hde; e.hen = hen; e.sample = -1;
    return e;
}
static void add(int page, Entry e) { P[page].e[P[page].n++] = e; }
static Entry tog(int* v, const char* de, const char* en, const char* hde, const char* hen) { Entry e = mk(E_TOGGLE, de, en, hde, hen); e.val = v; return e; }
static Entry num(int* v, int mn, int mx, int st, const char* ude, const char* uen, const char* de, const char* en, const char* hde, const char* hen) {
    Entry e = mk(E_NUM, de, en, hde, hen); e.val = v; e.mn = mn; e.mx = mx; e.step = st; e.unitDe = ude; e.unitEn = uen; return e;
}
static Entry sub(int s, const char* de, const char* en, const char* hde, const char* hen) { Entry e = mk(E_SUB, de, en, hde, hen); e.sub = s; return e; }
static Entry act(int a, const char* de, const char* en, const char* hde, const char* hen) { Entry e = mk(E_ACTION, de, en, hde, hen); e.act = a; return e; }
static Entry back() { return mk(E_BACK, "Zurueck", "Back", "Zurueck zur vorigen Ebene.", "Back to the previous level."); }

static void build() {
    if (g_nPages) return;
    memset(P, 0, sizeof(P));
    // 0: Hauptebene
    P[0].de = "Mod-Menue"; P[0].en = "Mod menu";
    add(0, sub(1, "Sprache und Stimme", "Language and voice", "Sprache des Mods, Stimme, Tempo, Lautstaerke und Ducking.", "Mod language, voice, rate, volume and ducking."));
    add(0, sub(2, "Vorlesen", "Reading", "Was der Mod vorliest: Menues, Bildschirmtexte, Story, Levelansagen.", "What the mod reads: menus, screen texts, story, stage announcements."));
    add(0, sub(6, "Orientierung im Level", "Orientation in stages", "Toene fuer Gegner, Schusslinie, Kollisionsgefahr, Extras, Bildschirmrand und Ansagen im Level.", "Tones for enemies, line of fire, collision danger, power-ups, screen edge and announcements in stages."));
    add(0, sub(7, "Erleichterungen", "Assists", "Unverwundbarkeit, Wandkollision und Spielgeschwindigkeit. Alles standardmaessig aus.", "Invulnerability, wall collision and game speed. All off by default."));
    add(0, sub(3, "Toene und Lautstaerke", "Tones and volume", "Lautstaerke der Orientierungstoene und Tontest.", "Volume of the cue tones and tone test."));
    add(0, sub(4, "Controller", "Controller", "Welche Controller-Tasten der Mod benutzt.", "Which controller buttons the mod uses."));
    add(0, sub(5, "Erweitert", "Advanced", "Protokoll, Strg-Taste, Anzeige des Menues beim Start.", "Logging, Ctrl key, showing this menu at start."));
    add(0, act(A_DONATE, "Donation", "Donation", "Oeffnet die Spendenseite im Browser.", "Opens the donation page in your browser."));
    add(0, act(A_GRYBYX, "Accessibility Mods by Grybyx", "Accessibility Mods by Grybyx", "Oeffnet die Seite mit weiteren Zugaenglichkeits-Mods.", "Opens the page with more accessibility mods."));
    add(0, act(A_SAVE, "Speichern", "Save", "Speichert alle Einstellungen und schliesst das Menue. Auch mit F11 oder Start.", "Saves all settings and closes the menu. Also with F11 or Start."));
    add(0, act(A_DISCARD, "Verwerfen", "Discard", "Schliesst das Menue und stellt die Werte von vor dem Oeffnen wieder her.", "Closes the menu and restores the values from before it was opened."));
    // 1: Sprache und Stimme
    P[1].de = "Sprache und Stimme"; P[1].en = "Language and voice";
    { Entry e = mk(E_CHOICE, "Sprachausgabe", "Speech output", "SAPI: klassische Stimmen. OneCore: die neueren Windows-Stimmen. Screenreader: der Mod spricht ueber NVDA, JAWS oder einen anderen laufenden Screenreader, auch mit Braille. Beides ueber die Bibliothek Prism. Die Aenderung gilt sofort.",
                      "SAPI: classic voices. OneCore: the newer Windows voices. Screen reader: the mod speaks through NVDA, JAWS or another running screen reader, also with braille. Both via the Prism library. Takes effect immediately.");
      e.val = &S.output; e.choicesDe = OUT_DE; e.choicesEn = OUT_EN; e.nChoices = 3; add(1, e); }
    { Entry e = mk(E_CHOICE, "Sprache des Mods", "Mod language", "Automatisch folgt der Sprache des Spiels. Das Spiel kennt Deutsch und Englisch.", "Automatic follows the game language. The game has German and English.");
      e.val = &S.modLang; e.choicesDe = LANG_DE_; e.choicesEn = LANG_EN_; e.nChoices = 3; add(1, e); }
    { Entry e = mk(E_VOICE, "Stimme", "Voice", "Stimme fuer die aktuelle Sprache. Standard nimmt die erste passende Stimme.", "Voice for the current language. Default picks the first matching voice.");
      e.val = &g_voiceDummy; add(1, e); }
    add(1, num(&S.rate, -10, 10, 1, "", "", "Sprechtempo", "Speech rate", "Von minus 10 bis 10. 0 ist normal. Im Spiel auch mit F7 schneller und Umschalt+F7 langsamer.", "From minus 10 to 10. 0 is normal. In game also F7 faster and Shift+F7 slower."));
    add(1, num(&S.volume, 0, 100, 5, "Prozent", "percent", "Lautstaerke der Sprache", "Speech volume", "Lautstaerke der Stimme.", "Volume of the voice."));
    add(1, tog(&S.duckSpeech, "Ducking bei Sprache", "Ducking while speaking", "Das Spiel wird leiser, solange der Mod spricht.", "The game gets quieter while the mod speaks."));
    add(1, tog(&S.duckTones, "Ducking bei Toenen", "Ducking for tones", "Das Spiel wird auch bei Toenen des Mods kurz leiser.", "The game also gets quieter briefly for mod tones."));
    add(1, num(&S.duckLevel, 10, 90, 10, "Prozent", "percent", "Ducking-Pegel", "Ducking level", "So laut bleibt das Spiel beim Ducking.", "Game volume while ducked."));
    add(1, back());
    // 2: Vorlesen
    P[2].de = "Vorlesen"; P[2].en = "Reading";
    add(2, tog(&S.readMenus, "Spielmenues vorlesen", "Read game menus", "Liest Menues, Optionen und Rueckfragen des Spiels.", "Reads the game's menus, options and dialogs."));
    add(2, tog(&S.menuPosition, "Position in Menues ansagen", "Announce position in menus", "Sagt zum Beispiel 3 von 7.", "Says for example 3 of 7."));
    add(2, tog(&S.clickTone, "Klick beim Blaettern", "Click when moving", "Kurzer Klick, wenn sich die Auswahl in einem Spielmenue aendert.", "Short click when the selection in a game menu changes."));
    add(2, tog(&S.readTexts, "Bildschirmtexte vorlesen", "Read screen texts", "Liest neue Texte auf dem Bildschirm, zum Beispiel Weiterspielen, Spielende, Bestenliste.", "Reads new texts on screen, for example continue, game over, high scores."));
    add(2, tog(&S.readStory, "Story-Texte vorlesen", "Read story texts", "Liest die Texte der Vorgeschichte und des Abspanns. Das Spiel spricht sie auch selbst, auf Englisch.", "Reads the story texts of intro and ending. The game also narrates them itself, in English."));
    add(2, tog(&S.stageAnnounce, "Szene und Level ansagen", "Announce scene and stage", "Sagt beim Start eines Levels, welche Szene und welches Level es ist.", "Announces scene and stage when a stage starts."));
    add(2, back());
    // 3: Toene
    P[3].de = "Toene und Lautstaerke"; P[3].en = "Tones and volume";
    { Entry e = num(&S.toneVolume, 0, 100, 5, "Prozent", "percent", "Lautstaerke der Toene", "Tone volume", "Lautstaerke aller Toene des Mods.", "Volume of all mod tones."); e.sample = SND_STAGE_START; add(3, e); }
    add(3, tog(&S.menuTones, "Toene im Mod-Menue vorspielen", "Preview tones in the mod menu", "Eintraege mit einem Ton spielen ihn nach der Ansage vor.", "Entries with a tone play it after being announced."));
    add(3, act(A_TONETEST, "Alle Toene vorspielen", "Play all tones", "Spielt jeden Ton des Mods mit Erklaerung vor.", "Plays every mod tone with an explanation."));
    add(3, back());
    // 4: Controller
    P[4].de = "Controller"; P[4].en = "Controller";
    { Entry e = mk(E_CHOICE, "Mod-Menue am Controller", "Mod menu on the controller", "Ansicht lange halten oeffnet das Mod-Menue, ein kurzer Druck geht weiter an das Spiel. Oder L3 und R3 zusammen.", "Holding View opens the mod menu, a short press still goes to the game. Or L3 and R3 together.");
      e.val = &S.padMenuButton; e.choicesDe = PADMENU_DE; e.choicesEn = PADMENU_EN; e.nChoices = 3; add(4, e); }
    add(4, tog(&S.padL3Status, "L3: Status", "L3: status", "Linken Stick druecken sagt die Anzeige des Spiels an. Das Spiel bekommt L3 dann nicht.", "Pressing the left stick reads the game's display. The game does not get L3 then."));
    add(4, tog(&S.padR3Repeat, "R3: letzte Ansage wiederholen", "R3: repeat last announcement", "Rechten Stick druecken wiederholt die letzte Ansage. Das Spiel bekommt R3 dann nicht.", "Pressing the right stick repeats the last announcement. The game does not get R3 then."));
    add(4, tog(&S.padStopSpeech, "LB und RB: Sprache stoppen", "LB and RB: stop speech", "Beide Schultertasten zusammen stoppen die Sprache. Das Spiel bekommt die Tasten trotzdem.", "Both shoulder buttons together stop speech. The game still gets the buttons."));
    add(4, back());
    // 5: Erweitert
    P[5].de = "Erweitert"; P[5].en = "Advanced";
    add(5, tog(&S.ctrlStops, "Strg stoppt die Sprache", "Ctrl stops speech", "Strg allein bricht jede Ansage ab. Achtung: im Spiel ist Strg auf der Tastatur Einzelschuss.", "Ctrl alone stops any announcement. Note: in the game Ctrl on the keyboard is single shot."));
    add(5, tog(&S.verbose, "Ausfuehrliches Protokoll", "Verbose logging", "Schreibt zusaetzliche Protokolle fuer die Entwicklung.", "Writes extra logs for development."));
    add(5, tog(&S.menuEveryStart, "Mod-Menue bei jedem Start zeigen", "Show mod menu at every start", "Zeigt dieses Menue vor jedem Spielstart.", "Shows this menu before every game start."));
    add(5, back());
    // 6: Orientierung im Level
    P[6].de = "Orientierung im Level"; P[6].en = "Orientation in stages";
    { Entry e = tog(&S.echo, "Gegner-Peilung", "Enemy locator", "Ein Ton vom naechsten Gegner vor dir. Seite zeigt vorne oder hinten, Tonhoehe zeigt oben oder unten, Tempo den Abstand.", "A tone from the nearest enemy ahead. Side shows ahead or behind, pitch shows above or below, tempo the distance."); e.sample = SND_ENEMY; add(6, e); }
    { Entry e = tog(&S.echoLine, "Heller Ton auf der Schusslinie", "Bright tone on the line of fire", "Steht der Gegner auf deiner Hoehe, wird der Ton hell und hart: jetzt schiessen.", "When the enemy is level with you the tone becomes bright and hard: shoot now."); e.sample = SND_ENEMY_LINE; add(6, e); }
    { Entry e = num(&S.echoVol, 0, 200, 10, "Prozent", "percent", "Lautstaerke der Gegner-Peilung", "Enemy locator volume", "Zusaetzliche Lautstaerke, damit die Peilung im Kampflaerm hoerbar bleibt.", "Extra volume so the locator stays audible in the noise of battle."); e.sample = SND_ENEMY; add(6, e); }
    add(6, num(&S.lineTol, 10, 80, 5, "Bildpunkte", "pixels", "Breite der Schusslinie", "Width of the line of fire", "Wie weit ober- oder unterhalb ein Gegner noch als auf deiner Linie gilt.", "How far above or below an enemy still counts as on your line."));
    { Entry e = tog(&S.warn, "Kollisionswarnung", "Collision warning", "Rauschen, wenn ein Gegner oder Geschoss ganz nah ist. Hoch von oben, tief von unten.", "Noise when an enemy or bullet is very close. High from above, low from below."); e.sample = SND_WARN; add(6, e); }
    { Entry e = tog(&S.powerTone, "Extra-Leitton", "Power-up guide tone", "Zwei helle Toene fuehren zur naechsten Blume oder zum naechsten Extra.", "Two bright tones lead to the nearest flower or power-up."); e.sample = SND_POWERUP; add(6, e); }
    { Entry e = tog(&S.edgeTone, "Ton am Bildschirmrand", "Screen edge tone", "Kurzes Rauschen, wenn du oben oder unten am Rand ankommst.", "Short noise when you reach the top or bottom edge."); e.sample = SND_EDGE; add(6, e); }
    { Entry e = tog(&S.extraInfo, "Extraleiste ansagen", "Announce extra bar", "Sagt an, welches Extra in der Leiste gerade ausgewaehlt ist, wenn eine Blume die Auswahl weiterschiebt.", "Announces which extra is selected in the bar when a flower moves the selection on."); e.sample = SND_EXTRA; add(6, e); }
    add(6, tog(&S.bossInfo, "Boss ansagen", "Announce boss", "Sagt Boss, wenn ein Boss erscheint. Die Peilung wechselt dann auf einen tiefen Ton.", "Says boss when a boss appears. The locator then switches to a low tone."));
    { Entry e = tog(&S.deathInfo, "Treffer ansagen", "Announce hits", "Sagt Getroffen, wenn du ein Leben verlierst.", "Says hit when you lose a life."); e.sample = SND_DEATH; add(6, e); }
    add(6, back());
    // 7: Erleichterungen
    P[7].de = "Erleichterungen"; P[7].en = "Assists";
    add(7, tog(&S.invuln, "Unverwundbar", "Invulnerable", "Nutzt den Godmode des Spiels: Gegner und Geschosse schaden dir nicht. Gegner bleiben besiegbar. Moeglicherweise gibt es dann keine Erfolge.", "Uses the game's godmode: enemies and bullets do not hurt you. Enemies can still be defeated. Achievements may be disabled."));
    add(7, tog(&S.noWalls, "Wandkollision aus", "Wall collision off", "Du kannst durch Waende und Hindernisse der Landschaft fliegen, ohne zu sterben.", "You can fly through walls and obstacles of the landscape without dying."));
    add(7, num(&S.gameSpeed, 50, 100, 10, "Prozent", "percent", "Spielgeschwindigkeit", "Game speed", "Verlangsamt das Spiel im Level. 100 ist normal. Versuch: wirkt nur, wenn das Spiel die Zeit der Engine nutzt.", "Slows the game down in stages. 100 is normal. Experimental: works only if the game uses the engine's time."));
    add(7, back());
    g_nPages = 8;
}

// ------------------------------------------------------------ Stimmenauswahl
static char* voice_setting(int lang) { bool oc = speech_output_running() == 1; return lang == LANG_DE ? (oc ? S.voiceDeOC : S.voiceDe) : (oc ? S.voiceEnOC : S.voiceEn); }
static int voice_index(int lang) {
    const char* cur = voice_setting(lang);
    if (!cur[0]) return 0;
    int n = speech_voice_count(lang);
    for (int i = 0; i < n; i++) if (str_cmp(speech_voice_name(lang, i), cur) == 0) return i + 1;
    return 0;
}

// ------------------------------------------------------------ Ansagen
static int g_page, g_sel;
static int g_stackPage[8], g_stackSel[8], g_depth;

static void entry_value(const Entry& e, Str* o) {
    bool de = mod_lang() == LANG_DE;
    switch (e.type) {
    case E_TOGGLE: o->add(*e.val ? (de ? "an" : "on") : (de ? "aus" : "off")); break;
    case E_NUM: o->addf("%d", *e.val); if (e.unitDe && e.unitDe[0]) o->addf(" %s", de ? e.unitDe : e.unitEn); break;
    case E_CHOICE: { int v = clampi(*e.val, 0, e.nChoices - 1); o->add(de ? e.choicesDe[v] : e.choicesEn[v]); break; }
    case E_VOICE: {
        if (speech_output_running() == 2) { o->add(de ? "vom Screenreader bestimmt" : "set by the screen reader"); break; }
        int l = mod_lang(); int i = voice_index(l);
        if (i == 0) o->add(de ? "Standard" : "default");
        else o->add(speech_voice_name(l, i - 1));
        break;
    }
    default: break;
    }
}
static void announce(bool withTitle) {
    Page& p = P[g_page]; Entry& e = p.e[g_sel];
    bool de = mod_lang() == LANG_DE;
    Str o; o.init();
    if (withTitle) o.addf("%s. ", de ? p.de : p.en);
    if (e.type == E_VOICE) o.addf(de ? "Stimme fuer %s" : "Voice for %s", mod_lang() == LANG_DE ? (de ? "Deutsch" : "German") : (de ? "Englisch" : "English"));
    else o.add(de ? e.de : e.en);
    if (e.type == E_TOGGLE || e.type == E_NUM || e.type == E_CHOICE || e.type == E_VOICE) { o.add(": "); entry_value(e, &o); }
    if (e.type == E_SUB) o.add(de ? ", Untermenue" : ", submenu");
    o.addf(de ? ". %d von %d" : ". %d of %d", g_sel + 1, p.n);
    speak(o.c(), true);
    o.free_();
    if (S.menuTones && e.sample >= 0) play((Sample)e.sample);
}
static void help() {
    Entry& e = P[g_page].e[g_sel];
    speak(mod_lang() == LANG_DE ? e.hde : e.hen, true);
}

static void tone_test() {
    Str o; o.init();
    speak(tr("Tontest. Jeder Ton wird mit Erklaerung vorgespielt.", "Tone test. Every tone is played with an explanation."), true);
    for (int s = 0; s < SND_COUNT; s++) {
        // warten, bis die Sprache ruhig ist
        u64 t0 = now_ms();
        Sleep(250);
        while (speech_busy() && now_ms() - t0 < 8000) { speech_poll(); Sleep(30); }
        o.clear(); o.addf("%s. %s", sample_name((Sample)s), sample_desc((Sample)s));
        speak(o.c(), false);
        t0 = now_ms(); Sleep(250);
        while (speech_busy() && now_ms() - t0 < 10000) { speech_poll(); Sleep(30); }
        play((Sample)s);
        Sleep(700);
    }
    o.free_();
}

void open_url(const char* url) {
    WCHAR* w = utf8_to_w(url);
    ShellExecuteW(0, L"open", w, 0, 0, SW_SHOWNORMAL);
    mem_free(w);
    Str o; o.init();
    o.addf(tr("Oeffne %s im Browser. Mit Alt und Tab kommst du zurueck ins Spiel.", "Opening %s in the browser. Use Alt and Tab to come back to the game."), url);
    speak(o.c(), true);
    o.free_();
}

// ------------------------------------------------------------ Erststart-Fenster (Steam Input braucht ein Fenster im Vordergrund)
static LRESULT WINAPI setup_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_KEYMENU) return 0;
    if (m == WM_CLOSE) return 0;
    return DefWindowProcW(h, m, w, l);
}
static void bring_front(HWND h) {
    HWND fg = GetForegroundWindow();
    DWORD fgT = fg ? GetWindowThreadProcessId(fg, 0) : 0, me = GetCurrentThreadId();
    if (fgT && fgT != me) AttachThreadInput(me, fgT, 1);
    ShowWindow(h, SW_SHOW); BringWindowToTop(h); SetForegroundWindow(h); SetActiveWindow(h); SetFocus(h);
    if (fgT && fgT != me) AttachThreadInput(me, fgT, 0);
    if (GetForegroundWindow() != h) {
        keybd_event(VK_MENU, 0, 0, 0x5A5A); keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0x5A5A);
        SetForegroundWindow(h);
    }
}
static void setup_window_create() {
    static bool reg;
    HINSTANCE inst = (HINSTANCE)g_self;
    if (!reg) {
        WNDCLASSEXW wc; memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc); wc.lpfnWndProc = setup_proc; wc.hInstance = inst;
        wc.lpszClassName = L"ApidyaAccessSetup"; wc.hCursor = LoadCursorW(0, (const WCHAR*)32512);
        RegisterClassExW(&wc);
        reg = true;
    }
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    g_setupWnd = CreateWindowExW(WS_EX_APPWINDOW, L"ApidyaAccessSetup", L"ApidyaAccess - Einrichtung / Setup", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                 sw / 4, sh / 4, sw / 2, sh / 2, 0, 0, inst, 0);
    if (g_setupWnd) { UpdateWindow(g_setupWnd); bring_front(g_setupWnd); }
    logf("Einrichtungsfenster %s.", g_setupWnd ? "erstellt" : "konnte nicht erstellt werden");
}
void setup_window_destroy() {
    if (g_setupWnd) { DestroyWindow(g_setupWnd); g_setupWnd = 0; logf("Einrichtungsfenster geschlossen."); }
}

// ------------------------------------------------------------ Hauptschleife
static bool pump() {
    MSG m;
    while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) {
        if (m.message == WM_QUIT) { PostMessageW(0, WM_QUIT, m.wParam, 0); return false; }
        if ((m.message >= WM_KEYFIRST && m.message <= WM_KEYLAST) || (m.message >= WM_MOUSEFIRST && m.message <= WM_MOUSELAST) || m.message == WM_INPUT) continue;
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    return true;
}

static void change(int dir) {
    Entry& e = P[g_page].e[g_sel];
    switch (e.type) {
    case E_TOGGLE: *e.val = !*e.val; play(*e.val ? SND_TOGGLE_ON : SND_TOGGLE_OFF); break;
    case E_NUM: {
        int v = *e.val + dir * e.step;
        if (v < e.mn || v > e.mx) { play(SND_MENU_EDGE); return; }
        *e.val = v;
        if (e.val == &S.rate || e.val == &S.volume) speech_apply_settings();
        break;
    }
    case E_CHOICE: {
        int v = *e.val + dir; if (v < 0) v = e.nChoices - 1; if (v >= e.nChoices) v = 0; *e.val = v;
        if (e.val == &S.output) {
            speech_restart();
            Str o; o.init(); entry_value(e, &o); speak(o.c(), true); o.free_();
            return;
        }
        break;
    }
    case E_VOICE: {
        if (speech_output_running() == 2) { speak(tr("Die Stimme bestimmt der Screenreader.", "The screen reader sets the voice."), true); return; }
        int l = mod_lang(); int n = speech_voice_count(l);
        if (n == 0) { speak(tr("Keine Stimme fuer diese Sprache gefunden.", "No voice found for this language."), true); return; }
        int i = voice_index(l) + dir;
        if (i < 0) i = n; if (i > n) i = 0;
        char* dst = voice_setting(l);
        if (i == 0) dst[0] = 0;
        else { const char* nm = speech_voice_name(l, i - 1); int k = 0; for (; nm[k] && k < 159; k++) dst[k] = nm[k]; dst[k] = 0; }
        speech_apply_settings();
        break;
    }
    default: return;
    }
    Str o; o.init(); entry_value(e, &o); speak(o.c(), true); o.free_();
    if (S.menuTones && e.sample >= 0) play((Sample)e.sample);
}

void modmenu_run(bool firstStart) {
    if (g_open) return;
    build();
    g_open = true;
    g_blockGamePad = true;
    Settings snapshot; memcpy(&snapshot, &S, sizeof(S));
    if (firstStart) setup_window_create();
    logf("Mod-Menue geoeffnet%s.", firstStart ? " (Erststart)" : "");
    g_page = 0; g_sel = 0; g_depth = 0;
    input_wait_release();
    Str o; o.init();
    if (firstStart) {
        o.addf(tr("%s Version %s. Einrichtung vor dem Spielstart. Pfeiltasten oder Steuerkreuz waehlen, Eingabe oder A aendert, F1 oder Y erklaert, Speichern startet das Spiel. ",
                  "%s version %s. Setup before the game starts. Arrow keys or D-pad to choose, Enter or A to change, F1 or Y explains, Save starts the game. "), MOD_NAME, MOD_VERSION);
        if (S.menuVersion > 0 && S.menuVersion < MENU_VERSION) o.add(tr("Das Menue hat neue Eintraege. ", "The menu has new entries. "));
    } else o.add(tr("Mod-Menue, das Spiel ist angehalten. ", "Mod menu, the game is paused. "));
    speak(o.c(), true);
    o.free_();
    // Erste Ansage nach der Begruessung
    announce(false);

    bool done = false, save = false;
    u64 lastStick = 0; int stickDir = 0;
    while (!done) {
        if (!pump()) { done = true; save = false; break; }
        if (g_shutdown) break;
        if (firstStart && g_setupWnd && GetForegroundWindow() != g_setupWnd) {
            static u64 lastFront; if (now_ms() - lastFront > 1500) { bring_front(g_setupWnd); lastFront = now_ms(); }
        }
        input_update();
        speech_poll();
        WORD pr = pad_pressed();
        // Stick als Steuerkreuz mit Wiederholung
        int sd = pad_ly() > 0.5f ? 1 : (pad_ly() < -0.5f ? 2 : (pad_lx() < -0.5f ? 3 : (pad_lx() > 0.5f ? 4 : 0)));
        bool sUp = false, sDown = false, sLeft = false, sRight = false;
        u64 t = now_ms();
        if (sd && (sd != stickDir || t - lastStick > 350)) {
            sUp = sd == 1; sDown = sd == 2; sLeft = sd == 3; sRight = sd == 4; lastStick = t;
        }
        stickDir = sd;
        bool up = key_pressed(VK_UP) || (pr & PB_UP) || sUp;
        bool down = key_pressed(VK_DOWN) || (pr & PB_DOWN) || sDown;
        bool left = key_pressed(VK_LEFT) || (pr & PB_LEFT) || sLeft;
        bool right = key_pressed(VK_RIGHT) || (pr & PB_RIGHT) || sRight;
        bool enter = key_pressed(VK_RETURN) || key_pressed(VK_SPACE) || (pr & PB_A);
        bool backk = key_pressed(VK_BACK) || key_pressed(VK_ESCAPE) || (pr & PB_B);
        bool hlp = key_pressed(VK_F1) || (pr & PB_Y);
        bool saveKey = key_pressed(VK_F1 + 10) || (pr & PB_START) || (S.padMenuButton == 1 && (pr & PB_BACK));
        if (S.ctrlStops && key_pressed(VK_CONTROL)) speech_silence();
        if (key_pressed(VK_HOME)) { g_sel = 0; announce(false); }
        if (key_pressed(VK_END)) { g_sel = P[g_page].n - 1; announce(false); }
        if (up) { if (g_sel > 0) { g_sel--; play(SND_CLICK); } else play(SND_MENU_EDGE); announce(false); }
        if (down) { if (g_sel < P[g_page].n - 1) { g_sel++; play(SND_CLICK); } else play(SND_MENU_EDGE); announce(false); }
        if (left) change(-1);
        if (right) change(1);
        if (hlp) help();
        if (saveKey) { done = true; save = true; break; }
        if (backk) {
            if (g_depth > 0) { g_depth--; g_page = g_stackPage[g_depth]; g_sel = g_stackSel[g_depth]; announce(true); }
            else if (firstStart) { speak(tr("Zum Starten Speichern waehlen oder F11 druecken.", "Choose Save or press F11 to start."), true); }
            else { done = true; save = false; break; }
        }
        if (enter) {
            Entry& e = P[g_page].e[g_sel];
            switch (e.type) {
            case E_SUB:
                if (g_depth < 7) { g_stackPage[g_depth] = g_page; g_stackSel[g_depth] = g_sel; g_depth++; g_page = e.sub; g_sel = 0; announce(true); }
                break;
            case E_BACK:
                if (g_depth > 0) { g_depth--; g_page = g_stackPage[g_depth]; g_sel = g_stackSel[g_depth]; announce(true); }
                break;
            case E_TOGGLE: case E_CHOICE: case E_VOICE: change(1); break;
            case E_NUM: change(1); break;
            case E_ACTION:
                if (e.act == A_SAVE) { done = true; save = true; }
                else if (e.act == A_DISCARD) { done = true; save = false; }
                else if (e.act == A_DONATE) open_url("https://buymeacoffee.com/blindretrogamer/");
                else if (e.act == A_GRYBYX) open_url("https://github.com/grybyx/");
                else if (e.act == A_TONETEST) tone_test();
                break;
            default: break;
            }
        }
        Sleep(15);
    }
    if (save) {
        S.firstStartDone = 1;
        S.menuVersion = MENU_VERSION;
        settings_save();
        speech_apply_settings();
        speak(firstStart ? tr("Gespeichert. Das Spiel startet.", "Saved. The game starts.") : tr("Gespeichert. Weiter im Spiel.", "Saved. Back to the game."), true);
        logf("Mod-Menue: gespeichert.");
    } else {
        memcpy(&S, &snapshot, sizeof(S));
        speech_apply_settings();
        if (firstStart) { S.firstStartDone = 1; S.menuVersion = MENU_VERSION; settings_save(); }
        speak(tr("Verworfen.", "Discarded."), true);
        logf("Mod-Menue: verworfen.");
    }
    if (speech_output_mismatch()) speech_restart();
    input_wait_release();
    g_blockGamePad = false;
    g_open = false;
}
