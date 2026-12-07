// Kern: Einstieg, dinput8-Weiterleitung, Pfade, Protokoll, Einstellungen, Hooks, Takt.
#include "mod.h"

WCHAR g_gameDir[520];
WCHAR g_modDir[520];
WCHAR g_binDir[520];
HMODULE g_self;
u64 g_exeBase;
bool g_isGame;
HWND g_gameWnd;
DWORD g_mainThread;
volatile bool g_shutdown;
Settings S;

static const u32 EXPECTED_TIMESTAMP = 0x6a8ef55f;

// ================================================================ dinput8-Weiterleitung
static HMODULE g_real;
static FARPROC real_proc(const char* name) {
    if (!g_real) {
        WCHAR p[520]; GetSystemDirectoryW(p, 500); wcat(p, L"\\dinput8.dll", 520);
        g_real = LoadLibraryW(p);
    }
    return g_real ? GetProcAddress(g_real, name) : 0;
}
extern "C" HRESULT WINAPI DirectInput8Create(HINSTANCE h, DWORD v, const GUID* r, void** o, void* u) {
    typedef HRESULT(WINAPI * F)(HINSTANCE, DWORD, const GUID*, void**, void*);
    F f = (F)real_proc("DirectInput8Create");
    return f ? f(h, v, r, o, u) : (HRESULT)0x80004005;
}
extern "C" HRESULT WINAPI DllCanUnloadNow() {
    typedef HRESULT(WINAPI * F)(); F f = (F)real_proc("DllCanUnloadNow"); return f ? f() : 1;
}
extern "C" HRESULT WINAPI DllGetClassObject(const GUID* a, const GUID* b, void** c) {
    typedef HRESULT(WINAPI * F)(const GUID*, const GUID*, void**); F f = (F)real_proc("DllGetClassObject");
    return f ? f(a, b, c) : (HRESULT)0x80040111;
}
extern "C" HRESULT WINAPI DllRegisterServer() { typedef HRESULT(WINAPI * F)(); F f = (F)real_proc("DllRegisterServer"); return f ? f() : (HRESULT)0x80004005; }
extern "C" HRESULT WINAPI DllUnregisterServer() { typedef HRESULT(WINAPI * F)(); F f = (F)real_proc("DllUnregisterServer"); return f ? f() : (HRESULT)0x80004005; }
extern "C" const void* WINAPI GetdfDIJoystick() { typedef const void*(WINAPI * F)(); F f = (F)real_proc("GetdfDIJoystick"); return f ? f() : 0; }

// ================================================================ Pfade
static bool dir_writable(const WCHAR* dir) {
    CreateDirectoryW(dir, 0);
    WCHAR t[600]; wcopy(t, dir, 600); wcat(t, L"schreibtest.tmp", 600);
    HANDLE h = CreateFileW(t, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h); DeleteFileW(t);
    return true;
}
void paths_init() {
    GetModuleFileNameW(0, g_gameDir, 500);
    size_t n = wlen(g_gameDir);
    while (n && g_gameDir[n - 1] != L'\\' && g_gameDir[n - 1] != L'/') n--;
    g_gameDir[n] = 0;
    wcopy(g_binDir, g_gameDir, 520); wcat(g_binDir, L"ApidyaAccess\\", 520);
    wcopy(g_modDir, g_binDir, 520);
    if (!dir_writable(g_modDir)) {
        WCHAR la[400];
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", la, 390)) {
            wcopy(g_modDir, la, 520); wcat(g_modDir, L"\\ApidyaAccess\\", 520);
            CreateDirectoryW(g_modDir, 0);
        }
    }
    WCHAR p[600]; wcopy(p, g_modDir, 600); wcat(p, L"Protokolle", 600); CreateDirectoryW(p, 0);
}

// ================================================================ Protokoll
static HANDLE g_log = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION g_logCs;
static bool g_logCsInit;
static void file_append(HANDLE h, const char* s, int n) { DWORD w; WriteFile(h, s, n, &w, 0); }

void log_init() {
    InitializeCriticalSection(&g_logCs); g_logCsInit = true;
    WCHAR p[600], q[600];
    wcopy(p, g_modDir, 600); wcat(p, L"ApidyaAccess.log", 600);
    wcopy(q, g_modDir, 600); wcat(q, L"ApidyaAccess_vorher.log", 600);
    MoveFileExW(p, q, MOVEFILE_REPLACE_EXISTING);
    g_log = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
}
static void stamp(char* b, int cap) {
    SYSTEMTIME t; GetLocalTime(&t);
    fmt(b, cap, "%02u:%02u:%02u.%03u ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
}
void logf(const char* f, ...) {
    if (g_log == INVALID_HANDLE_VALUE) return;
    char buf[2048]; stamp(buf, 32); int k = (int)strlen(buf);
    va_list ap; va_start(ap, f); int r = fmt_v(buf + k, sizeof(buf) - k - 3, f, ap); va_end(ap);
    int n = k + r; if (n > (int)sizeof(buf) - 3) n = sizeof(buf) - 3;
    buf[n++] = '\r'; buf[n++] = '\n';
    if (g_logCsInit) EnterCriticalSection(&g_logCs);
    file_append(g_log, buf, n);
    if (g_logCsInit) LeaveCriticalSection(&g_logCs);
}
void log_flush() { if (g_log != INVALID_HANDLE_VALUE) FlushFileBuffers(g_log); }

void plog_raw(const char* proto, const char* text) {
    if (!g_logCsInit) return;
    SYSTEMTIME t; GetLocalTime(&t);
    char name[128]; fmt(name, sizeof(name), "Protokolle\\%s_%04u-%02u-%02u.txt", proto, t.wYear, t.wMonth, t.wDay);
    WCHAR* wn = utf8_to_w(name);
    WCHAR p[700]; wcopy(p, g_modDir, 700); wcat(p, wn, 700); mem_free(wn);
    EnterCriticalSection(&g_logCs);
    HANDLE h = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h != INVALID_HANDLE_VALUE) {
        SetFilePointer(h, 0, 0, FILE_END);
        char st[32]; stamp(st, sizeof(st));
        file_append(h, st, (int)strlen(st));
        file_append(h, text, (int)strlen(text));
        file_append(h, "\r\n", 2);
        CloseHandle(h);
    }
    LeaveCriticalSection(&g_logCs);
}
void plog(const char* proto, const char* f, ...) {
    char* buf = (char*)mem_alloc(8192);
    va_list ap; va_start(ap, f); fmt_v(buf, 8192, f, ap); va_end(ap);
    plog_raw(proto, buf);
    mem_free(buf);
}

// ================================================================ Einstellungen (INI)
void settings_defaults(Settings* s) {
    memset(s, 0, sizeof(*s));
    s->modLang = 0; s->rate = 0; s->volume = 100;
    s->duckSpeech = 1; s->duckTones = 0; s->duckLevel = 60;
    s->readMenus = 1; s->readTexts = 1; s->readStory = 1; s->menuPosition = 1;
    s->menuTones = 1; s->clickTone = 1; s->toneVolume = 70; s->stageAnnounce = 1;
    s->padMenuButton = 1; s->padL3Status = 1; s->padR3Repeat = 1; s->padStopSpeech = 0;
    s->ctrlStops = 1; s->verbose = 0; s->menuEveryStart = 0;
    s->firstStartDone = 0; s->menuVersion = 0; s->controlsVersion = 0;
    s->output = 0;
    s->echo = 1; s->echoLine = 1; s->echoVol = 100; s->lineTol = 30; s->warn = 1; s->powerTone = 1; s->edgeTone = 1;
    s->bossInfo = 1; s->extraInfo = 1; s->deathInfo = 1;
    s->invuln = 0; s->noWalls = 0; s->gameSpeed = 100;
}
struct IniKey { const char* key; int* val; };
static IniKey* ini_keys(int* n) {
    static IniKey k[] = {
        {"ModLang", &S.modLang}, {"Rate", &S.rate}, {"Volume", &S.volume},
        {"DuckSpeech", &S.duckSpeech}, {"DuckTones", &S.duckTones}, {"DuckLevel", &S.duckLevel},
        {"ReadMenus", &S.readMenus}, {"ReadTexts", &S.readTexts}, {"ReadStory", &S.readStory},
        {"MenuPosition", &S.menuPosition}, {"MenuTones", &S.menuTones}, {"ClickTone", &S.clickTone},
        {"ToneVolume", &S.toneVolume}, {"StageAnnounce", &S.stageAnnounce},
        {"PadMenuButton", &S.padMenuButton}, {"PadL3Status", &S.padL3Status}, {"PadR3Repeat", &S.padR3Repeat},
        {"PadStopSpeech", &S.padStopSpeech}, {"CtrlStopsSpeech", &S.ctrlStops}, {"VerboseLog", &S.verbose},
        {"MenuEveryStart", &S.menuEveryStart}, {"FirstStartDone", &S.firstStartDone},
        {"MenuVersion", &S.menuVersion}, {"ControlsVersion", &S.controlsVersion},
        {"Output", &S.output}, {"EnemyEcho", &S.echo}, {"EchoLineTone", &S.echoLine}, {"EchoVolume", &S.echoVol},
        {"LineTolerance", &S.lineTol}, {"CollisionWarning", &S.warn}, {"PowerupTone", &S.powerTone}, {"EdgeTone", &S.edgeTone},
        {"BossInfo", &S.bossInfo}, {"ExtraBarInfo", &S.extraInfo}, {"DeathInfo", &S.deathInfo},
        {"Invulnerable", &S.invuln}, {"NoWallCollision", &S.noWalls}, {"GameSpeed", &S.gameSpeed},
    };
    *n = sizeof(k) / sizeof(k[0]);
    return k;
}
static void ini_path(WCHAR* p) { wcopy(p, g_modDir, 600); wcat(p, L"ApidyaAccess.ini", 600); }

void settings_load() {
    settings_defaults(&S);
    WCHAR p[600]; ini_path(p);
    HANDLE h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) { logf("Keine INI gefunden, Standardwerte."); return; }
    DWORD sz = GetFileSize(h, 0);
    if (sz > 200000) sz = 200000;
    char* buf = (char*)mem_alloc(sz + 2);
    DWORD rd_ = 0; ReadFile(h, buf, sz, &rd_, 0); CloseHandle(h);
    buf[rd_] = 0;
    char* s = buf;
    if ((u8)s[0] == 0xEF && (u8)s[1] == 0xBB && (u8)s[2] == 0xBF) s += 3;
    int nk; IniKey* keys = ini_keys(&nk);
    while (*s) {
        char* e = s; while (*e && *e != '\n' && *e != '\r') e++;
        char save = *e; *e = 0;
        char* eq = s; while (*eq && *eq != '=') eq++;
        if (*eq == '=' && *s != ';' && *s != '[') {
            *eq = 0; const char* k = s; const char* v = eq + 1;
            bool found = false;
            for (int i = 0; i < nk; i++) if (str_icmp(k, keys[i].key) == 0) { *keys[i].val = str_to_int(v, *keys[i].val); found = true; }
            if (!found) {
                char* dst = 0;
                if (str_icmp(k, "VoiceDe") == 0) dst = S.voiceDe;
                else if (str_icmp(k, "VoiceEn") == 0) dst = S.voiceEn;
                else if (str_icmp(k, "VoiceDeOneCore") == 0) dst = S.voiceDeOC;
                else if (str_icmp(k, "VoiceEnOneCore") == 0) dst = S.voiceEnOC;
                if (dst) { int i = 0; for (; v[i] && i < 159; i++) dst[i] = v[i]; dst[i] = 0; }
            }
        }
        *e = save;
        s = e; while (*s == '\r' || *s == '\n') s++;
    }
    mem_free(buf);
    S.rate = clampi(S.rate, -10, 10); S.volume = clampi(S.volume, 0, 100);
    S.duckLevel = clampi(S.duckLevel, 10, 90); S.toneVolume = clampi(S.toneVolume, 0, 100);
    S.modLang = clampi(S.modLang, 0, 2); S.padMenuButton = clampi(S.padMenuButton, 0, 2);
    S.output = clampi(S.output, 0, 2); S.echoVol = clampi(S.echoVol, 0, 200); S.lineTol = clampi(S.lineTol, 10, 80);
    S.gameSpeed = clampi(S.gameSpeed, 50, 100);
    // Neue Standardbelegung einmalig uebernehmen
    if (S.controlsVersion < CONTROLS_VERSION) {
        S.controlsVersion = CONTROLS_VERSION;
    }
    logf("Einstellungen geladen.");
}
void settings_save() {
    Str o; o.init();
    o.add("; ApidyaAccess Einstellungen\r\n[ApidyaAccess]\r\n");
    int nk; IniKey* keys = ini_keys(&nk);
    for (int i = 0; i < nk; i++) o.addf("%s=%d\r\n", keys[i].key, *keys[i].val);
    o.addf("VoiceDe=%s\r\nVoiceEn=%s\r\nVoiceDeOneCore=%s\r\nVoiceEnOneCore=%s\r\n", S.voiceDe, S.voiceEn, S.voiceDeOC, S.voiceEnOC);
    WCHAR p[600]; ini_path(p);
    HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, o.c(), o.n, &w, 0); CloseHandle(h); }
    else logf("INI konnte nicht geschrieben werden (Fehler %u).", GetLastError());
    o.free_();
}

// ================================================================ IAT-Hooks
static void* patch_iat(u64 base, const char* dll, const char* func, int ordinal, void* repl) {
    u64 nt = base + rdd(base + 0x3c);
    u32 impRva = rdd(nt + 24 + 112 + 8);
    if (!impRva) return 0;
    for (IMAGE_IMPORT_DESCRIPTOR* d = (IMAGE_IMPORT_DESCRIPTOR*)(base + impRva); d->Name; d++) {
        const char* name = (const char*)(base + d->Name);
        if (str_icmp(name, dll) != 0) continue;
        u64* thunk = (u64*)(base + d->FirstThunk);
        u64* orig = (u64*)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        for (int i = 0; orig[i]; i++) {
            bool match = false;
            if (orig[i] >> 63) match = ordinal && (int)(orig[i] & 0xffff) == ordinal;
            else match = func && str_cmp((const char*)(base + (orig[i] & 0x7fffffff) + 2), func) == 0;
            if (!match) continue;
            void* old = (void*)thunk[i];
            DWORD op;
            VirtualProtect(&thunk[i], 8, PAGE_READWRITE, &op);
            thunk[i] = (u64)repl;
            VirtualProtect(&thunk[i], 8, op, &op);
            return old;
        }
    }
    return 0;
}

typedef BOOL(WINAPI* PeekMessageA_t)(MSG*, HWND, UINT, UINT, UINT);
typedef HWND(WINAPI* CreateWindowExW_t)(DWORD, const WCHAR*, const WCHAR*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*);
typedef DWORD(WINAPI* XInputGetState_t)(DWORD, XINPUT_STATE*);
static PeekMessageA_t o_PeekMessageA;
static CreateWindowExW_t o_CreateWindowExW;
static XInputGetState_t o_XInputGetState;
static bool g_inTick;
static u64 g_lastTick;
static bool g_firstWindow;
static u64 g_gameWndAt;
static bool g_ticked;
extern HWND g_setupWnd;
void setup_window_destroy();

static void watch_msg(const MSG* m) {
    if (g_shutdown || !m) return;
    if (m->message == WM_QUIT) core_shutdown("WM_QUIT");
    else if (m->message == WM_ENDSESSION && m->wParam) core_shutdown("WM_ENDSESSION");
    else if (m->hwnd && m->hwnd == g_gameWnd) {
        if (m->message == WM_CLOSE) core_shutdown("WM_CLOSE");
        else if (m->message == WM_DESTROY) core_shutdown("WM_DESTROY");
        else if (m->message == WM_SYSCOMMAND && (m->wParam & 0xFFF0) == SC_CLOSE) core_shutdown("SC_CLOSE");
    }
}

static BOOL WINAPI hk_PeekMessageA(MSG* m, HWND h, UINT a, UINT b, UINT r) {
    // Ersatz: kommt 3 s nach dem Spielfenster kein Takt, den Thread uebernehmen, der PeekMessageA ruft
    if (!g_shutdown && !g_ticked && g_gameWnd && now_ms() - g_gameWndAt > 3000 && GetCurrentThreadId() != g_mainThread) {
        logf("Kein Takt im Fensterthread %u - Takt jetzt ueber Thread %u.", g_mainThread, GetCurrentThreadId());
        g_mainThread = GetCurrentThreadId(); g_gameWndAt = now_ms();
    }
    if (!g_shutdown && !g_inTick && g_mainThread && GetCurrentThreadId() == g_mainThread) {
        if (!g_ticked) { g_ticked = true; logf("Erster Mod-Takt im Thread %u.", g_mainThread); }
        u64 t = now_ms();
        if (t - g_lastTick >= 10) {
            g_lastTick = t; g_inTick = true;
            core_tick();
            g_inTick = false;
        }
    }
    BOOL ok = o_PeekMessageA(m, h, a, b, r);
    if (ok && (r & PM_REMOVE)) watch_msg(m);
    return ok;
}

static void before_first_window() {
    speech_start();
    bool show = !S.firstStartDone || S.menuEveryStart || S.menuVersion < MENU_VERSION;
    logf("Erststart-Pruefung: FirstStartDone=%d MenuEveryStart=%d MenuVersion=%d -> %s",
         S.firstStartDone, S.menuEveryStart, S.menuVersion, show ? "Mod-Menue vor dem Spiel" : "direkt ins Spiel");
    if (show) modmenu_run(true);
}

static HWND WINAPI hk_CreateWindowExW(DWORD ex, const WCHAR* cls, const WCHAR* title, DWORD style, int x, int y, int w, int h,
                                      HWND parent, HMENU menu, HINSTANCE inst, void* param) {
    char cname[128] = "?";
    if ((u64)cls < 0x10000) fmt(cname, sizeof(cname), "#%u", (unsigned)(u64)cls);
    else { char* c = w_to_utf8(cls); fmt(cname, sizeof(cname), "%s", c); mem_free(c); }
    bool ours = str_cmp(cname, "ApidyaAccessSetup") == 0;
    if (!ours && !g_firstWindow && !g_shutdown) {
        g_firstWindow = true;
        before_first_window();
    }
    HWND r = o_CreateWindowExW(ex, cls, title, style, x, y, w, h, parent, menu, inst, param);
    if (!ours) {
        logf("Fenster erstellt: Klasse %s, Stil %x, Eltern %p -> %p (Thread %u)", cname, style, parent, r, GetCurrentThreadId());
        // Das Spielfenster hat den Desktop als Eltern (z. B. 0x1000c), deshalb nur Kindfenster ausschliessen
        if (r && !g_gameWnd && !(style & 0x40000000 /*WS_CHILD*/) && (style & (WS_OVERLAPPEDWINDOW | WS_POPUP))) {
            g_gameWnd = r; g_mainThread = GetCurrentThreadId(); g_gameWndAt = now_ms();
            logf("Spielfenster erkannt, Takt ueber PeekMessageA im Thread %u.", g_mainThread);
            if (g_setupWnd) setup_window_destroy();
        }
    }
    return r;
}

// Zustand fuer die Ansicht-Taste: kurze Druecke an das Spiel weiterreichen
volatile u64 g_injectBackUntil;
static DWORD WINAPI hk_XInputGetState(DWORD idx, XINPUT_STATE* st) {
    DWORD r = o_XInputGetState(idx, st);
    if (r == 0 && st) {
        if (g_blockGamePad) {
            memset(&st->Gamepad, 0, sizeof(st->Gamepad));
        } else {
            st->Gamepad.wButtons &= (WORD)~g_padMask;
            if (g_injectBackUntil && now_ms() < g_injectBackUntil) st->Gamepad.wButtons |= XINPUT_GAMEPAD_BACK;
        }
    }
    return r;
}

DWORD real_xinput_get_state(DWORD idx, XINPUT_STATE* st) {
    static XInputGetState_t f;
    static bool tried;
    if (!tried) {
        tried = true;
        HMODULE m = LoadLibraryW(L"xinput1_4.dll");
        if (!m) m = LoadLibraryW(L"xinput1_3.dll");
        if (!m) m = LoadLibraryW(L"xinput9_1_0.dll");
        if (m) f = (XInputGetState_t)GetProcAddress(m, "XInputGetState");
        logf("XInput fuer den Mod: %s", f ? "geladen" : "nicht verfuegbar");
    }
    if (!f) return 1167;
    return f(idx, st);
}

static void install_hooks() {
    u64 b = g_exeBase;
    o_PeekMessageA = (PeekMessageA_t)patch_iat(b, "USER32.dll", "PeekMessageA", 0, (void*)hk_PeekMessageA);
    o_CreateWindowExW = (CreateWindowExW_t)patch_iat(b, "USER32.dll", "CreateWindowExW", 0, (void*)hk_CreateWindowExW);
    o_XInputGetState = (XInputGetState_t)patch_iat(b, "XINPUT1_4.dll", "XInputGetState", 2, (void*)hk_XInputGetState);
    logf("Hooks: PeekMessageA %s, CreateWindowExW %s, XInputGetState %s",
         o_PeekMessageA ? "ok" : "FEHLT", o_CreateWindowExW ? "ok" : "FEHLT", o_XInputGetState ? "ok" : "FEHLT");
    if (!o_PeekMessageA) {
        // Ohne Takt gibt es keinen Mod; trotzdem weiter laufen lassen
        logf("WARNUNG: Ohne PeekMessageA-Hook kein Mod-Takt.");
    }
}

// ================================================================ Takt
static u64 g_menuButtonDown;
static bool g_menuButtonUsed;
static u64 g_l3Down, g_r3Down;
static bool g_chordL3R3, g_chordLBRB;

static bool foreground_is_ours() {
    HWND f = GetForegroundWindow();
    if (!f) return false;
    DWORD pid = 0; GetWindowThreadProcessId(f, &pid);
    return pid == GetCurrentProcessId();
}

void update_pad_mask() {
    WORD m = 0;
    if (S.padMenuButton == 1) m |= XINPUT_GAMEPAD_BACK;
    if (S.padMenuButton == 2) m |= XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
    if (S.padL3Status) m |= XINPUT_GAMEPAD_LEFT_THUMB;
    if (S.padR3Repeat) m |= XINPUT_GAMEPAD_RIGHT_THUMB;
    g_padMask = m;
}

void core_tick() {
    if (g_shutdown) return;
    input_update();
    speech_poll();
    update_pad_mask();
    bool fg = foreground_is_ours();
    u64 t = now_ms();

    if (fg) {
        // Strg allein: Sprache stoppen
        if (S.ctrlStops && key_pressed(VK_CONTROL) && !shift_down() && !alt_down()) speech_silence();
        bool ctrl = ctrl_down(), shift = shift_down(), alt = alt_down();
        if (key_pressed(VK_F1 + 10) && !ctrl && !alt) { modmenu_run(false); return; }      // F11
        if (key_pressed(VK_F1 + 8) && !alt) speech_repeat();                               // F9
        if (key_pressed(VK_F1 + 9) && !alt) speech_silence();                              // F10
        if (key_pressed(VK_F1 + 1) && !alt) game_read_screen();                            // F2
        if (key_pressed(VK_F1 + 2) && !alt) game_repeat_menu();                            // F3
        if (key_pressed(VK_F1 + 3) && !alt) game_keyhelp();                                // F4 (nicht Alt+F4)
        if (key_pressed(VK_F1 + 4) && !alt && !shift) game_status();                       // F5
        if (key_pressed(VK_F1 + 11) && !alt) game_mark(ctrl);                              // F12 / Strg+F12
        if (key_pressed(VK_F1 + 6) && !alt && !ctrl) {                                     // F7 / Umschalt+F7
            int r = S.rate + (shift ? -1 : 1);
            if (r >= -10 && r <= 10) { S.rate = r; speech_apply_settings(); settings_save(); }
            char b[64]; fmt(b, sizeof(b), "%s %d", tr("Tempo", "Rate"), S.rate); speak(b, true);
        }
    }

    // Controller (nur, wenn das Spiel im Vordergrund ist)
    if (!fg) {
        g_menuButtonDown = 0; g_l3Down = g_r3Down = 0; g_chordL3R3 = g_chordLBRB = false;
        game_tick();
        return;
    }
    WORD down = pad_buttons(), pr = pad_pressed(), rel = pad_released();
    (void)pr;
    if (S.padMenuButton == 1) {
        if (down & XINPUT_GAMEPAD_BACK) {
            if (!g_menuButtonDown) { g_menuButtonDown = t; g_menuButtonUsed = false; }
            else if (!g_menuButtonUsed && t - g_menuButtonDown >= 700) {
                g_menuButtonUsed = true;
                modmenu_run(false);
                g_menuButtonDown = 0;
                return;
            }
        } else if (g_menuButtonDown) {
            if (!g_menuButtonUsed) g_injectBackUntil = t + 90;   // kurzer Druck gehoert dem Spiel
            g_menuButtonDown = 0;
        }
    } else g_menuButtonDown = 0;

    bool l3 = (down & XINPUT_GAMEPAD_LEFT_THUMB) != 0, r3 = (down & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;
    if (S.padMenuButton == 2 && l3 && r3 && !g_chordL3R3) {
        g_chordL3R3 = true; g_l3Down = g_r3Down = 0;
        modmenu_run(false);
        return;
    }
    if (!l3 && !r3) g_chordL3R3 = false;
    if (!g_chordL3R3) {
        if (l3 && !g_l3Down) g_l3Down = t;
        if (r3 && !g_r3Down) g_r3Down = t;
        if ((rel & XINPUT_GAMEPAD_LEFT_THUMB) && g_l3Down) { if (S.padL3Status) game_status(); g_l3Down = 0; }
        if ((rel & XINPUT_GAMEPAD_RIGHT_THUMB) && g_r3Down) { if (S.padR3Repeat) speech_repeat(); g_r3Down = 0; }
    } else { g_l3Down = g_r3Down = 0; }
    bool lb = (down & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0, rb = (down & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
    if (S.padStopSpeech && lb && rb) { if (!g_chordLBRB) { g_chordLBRB = true; speech_silence(); } }
    else if (!lb && !rb) g_chordLBRB = false;

    game_tick();

    // Nach einem Update mit neuen Eintraegen das Menue einmal zeigen
    if (S.firstStartDone && S.menuVersion < MENU_VERSION && g_gameWnd) {
        static u64 shownAt;
        if (!shownAt) shownAt = t;
        else if (t - shownAt > 4000) { shownAt = ~0ull; modmenu_run(false); }
    }
}

void core_shutdown(const char* why) {
    if (g_shutdown) return;
    g_shutdown = true;
    logf("Spiel wird beendet (%s). Mod stoppt.", why);
    game_on_shutdown();
    duck_restore_all();
    speech_stop_server();
    log_flush();
}

// ================================================================ Einstieg
static bool is_game_process() {
    WCHAR p[520]; GetModuleFileNameW(0, p, 500);
    char* u = w_to_utf8(p);
    str_lower_ascii(u);
    bool r = str_ends(u, "\\apidya.exe") || str_ends(u, "/apidya.exe");
    mem_free(u);
    return r;
}

extern "C" BOOL WINAPI DllMain(HMODULE h, DWORD reason, void*) {
    if (reason == 1) {
        g_self = h;
        if (!is_game_process()) return 1;   // in fremden Prozessen passiv bleiben
        g_isGame = true;
        g_exeBase = (u64)GetModuleHandleW(0);
        paths_init();
        log_init();
        SYSTEMTIME t; GetLocalTime(&t);
        logf("%s %s gestartet am %02u.%02u.%04u", MOD_NAME, MOD_VERSION, t.wDay, t.wMonth, t.wYear);
        u32 ts = rdd(g_exeBase + rdd(g_exeBase + 0x3c) + 8);
        logf("apidya.exe Zeitstempel %x (%s)", ts, ts == EXPECTED_TIMESTAMP ? "bekannte Version" : "UNBEKANNTE Version - Adressen pruefen");
        {
            char* d = w_to_utf8(g_modDir); logf("Datenordner: %s", d); mem_free(d);
        }
        settings_load();
        input_init();
        game_init();
        install_hooks();
    } else if (reason == 0) {
        if (g_isGame && !g_shutdown) {
            g_shutdown = true;
            logf("DLL wird entladen.");
            log_flush();
        }
    }
    return 1;
}
