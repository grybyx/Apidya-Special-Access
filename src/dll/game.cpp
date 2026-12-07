// Spiel: Szenengraph von Axmol lesen (Menues, Texte, Szenen), Ansagen, Diagnose.
#include "mod.h"

// ------------------------------------------------------------ Adressen (apidya.exe, Zeitstempel 6a8ef55f)
static const u64 RVA_DIRECTOR = 0xa705268;     // ax::Director::s_SharedDirector
static const u64 RVA_LANG = 0xa6e1828;         // Sprachindex der Lokalisierung (0 englisch, 1 deutsch)
// ax::Node
static const u64 N_POS_X = 0x54, N_POS_Y = 0x58;
static const u64 N_CHILDREN = 0x160;           // std::vector<Node*> begin/end
static const u64 N_PARENT = 0x180;
static const u64 N_VISIBLE = 0x1ea;
static const u64 N_DISP_OPACITY = 0x213;
static const u64 DIR_RUNNING_SCENE = 0x160;
static const u64 LABEL_TEXT = 0x358;           // ax::Label::_utf8Text (std::string)
// flcody::MenuPanel
static const u64 MP_ITEMS = 0x3e8, MP_SELECTED = 0x400;
// flcody::MenuItemBase / MenuItem
static const u64 MI_ID = 0x330, MI_VALUE = 0x350, MI_ENABLED = 0x370, MI_TEXT = 0x378;
static const u64 MR_MIN = 0x3c8, MR_MAX = 0x3cc, MR_VAL = 0x3d0;
// flcody::MessageBoxA
static const u64 MB_TEXT = 0x3c0, MB_PANEL = 0x3c8;
// flcody::Sprite (Spielobjekte)
static const u64 SP_X = 0x94, SP_Y = 0x98, SP_ACTIVE = 0x149, SP_HP = 0x144;

static bool g_knownExe;

// ------------------------------------------------------------ sicheres Lesen
__declspec(noinline) static void raw_copy(volatile u8* d, const volatile u8* s, size_t n) {
    for (size_t i = 0; i < n; i++) d[i] = s[i];
}
bool rd(void* dst, u64 src, size_t n) {
    if (src < 0x10000 || src > 0x7FFFFFFFFFFFull) { memset(dst, 0, n); return false; }
    __try { raw_copy((volatile u8*)dst, (const volatile u8*)src, n); return true; }
    __except (1) { memset(dst, 0, n); return false; }
}
u64 rdq(u64 a) { u64 v = 0; rd(&v, a, 8); return v; }
u32 rdd(u64 a) { u32 v = 0; rd(&v, a, 4); return v; }
u8 rdb(u64 a) { u8 v = 0; rd(&v, a, 1); return v; }
float rdf(u64 a) { float v = 0; rd(&v, a, 4); return v; }
bool rd_stdstring(u64 a, char* out, int cap) {
    out[0] = 0;
    u64 size = rdq(a + 16), res = rdq(a + 24);
    if (size == 0) return true;
    if (size > 8192 || res < size) return false;
    u64 p = res >= 16 ? rdq(a) : a;
    int n = (int)(size < (u64)cap - 1 ? size : (u64)cap - 1);
    if (!rd(out, p, n)) { out[0] = 0; return false; }
    out[n] = 0;
    return true;
}

// ------------------------------------------------------------ RTTI
enum {
    CF_VALID = 1, CF_NODE = 2, CF_LABEL = 4, CF_PANEL = 8, CF_ITEMBASE = 16, CF_ITEM = 32, CF_RANGE = 64, CF_TOGGLE = 128,
    CF_MSGBOX = 256, CF_STAGE = 512, CF_TRANSITION = 1024, CF_SPRITE = 2048, CF_SCENE = 4096,
    CF_KI = 8192, CF_BOB = 16384, CF_POWERUP = 32768, CF_BEE = 65536, CF_EXTRABAR = 131072
};
struct ClassInfo { u64 vt; u32 flags; char name[100]; };
static ClassInfo* g_cls;   // 4096 Eintraege
static int g_clsUsed;
static u64 g_imgEnd;

static bool in_image(u64 a) { return a >= g_exeBase && a < g_imgEnd; }
static const ClassInfo* class_of(u64 obj) {
    if (!g_cls) return 0;
    u64 vt = rdq(obj);
    if (!vt || !in_image(vt) || (vt & 7)) return 0;
    if (g_clsUsed > 3000) { memset(g_cls, 0, sizeof(ClassInfo) * 4096); g_clsUsed = 0; }
    u32 h = (u32)((vt >> 3) * 2654435761u) & 4095;
    for (int i = 0; i < 4096; i++) {
        ClassInfo& c = g_cls[(h + i) & 4095];
        if (c.vt == vt) return c.flags ? &c : 0;
        if (c.vt == 0) {
            g_clsUsed++;
            c.vt = vt; c.flags = 0; c.name[0] = 0;
            u64 col = rdq(vt - 8);
            if (!in_image(col) || rdd(col) != 1) return 0;
            u64 td = g_exeBase + rdd(col + 12);
            char nm[100]; memset(nm, 0, sizeof(nm));
            if (!in_image(td) || !rd(nm, td + 16, 99)) return 0;
            nm[99] = 0;
            if (!str_starts(nm, ".?A")) return 0;
            memcpy(c.name, nm, 100);
            u32 f = CF_VALID;
            u64 chd = g_exeBase + rdd(col + 16);
            u32 nb = rdd(chd + 8);
            u64 arr = g_exeBase + rdd(chd + 12);
            if (nb > 64) nb = 64;
            for (u32 b = 0; b < nb; b++) {
                u64 bcd = g_exeBase + rdd(arr + 4 * b);
                u64 btd = g_exeBase + rdd(bcd);
                char bn[100]; memset(bn, 0, sizeof(bn));
                rd(bn, btd + 16, 99); bn[99] = 0;
                if (!str_cmp(bn, ".?AVNode@ax@@")) f |= CF_NODE;
                else if (!str_cmp(bn, ".?AVLabel@ax@@")) f |= CF_LABEL;
                else if (!str_cmp(bn, ".?AVMenuPanel@flcody@@")) f |= CF_PANEL;
                else if (!str_cmp(bn, ".?AVMenuItemBase@flcody@@")) f |= CF_ITEMBASE;
                else if (!str_cmp(bn, ".?AVMenuItem@flcody@@")) f |= CF_ITEM;
                else if (!str_cmp(bn, ".?AVMenuItemRange@flcody@@")) f |= CF_RANGE;
                else if (!str_cmp(bn, ".?AVMenuItemToggle@flcody@@")) f |= CF_TOGGLE;
                else if (!str_cmp(bn, ".?AVMessageBoxA@flcody@@")) f |= CF_MSGBOX;
                else if (!str_cmp(bn, ".?AVStage@@")) f |= CF_STAGE;
                else if (!str_cmp(bn, ".?AVTransitionScene@ax@@")) f |= CF_TRANSITION;
                else if (!str_cmp(bn, ".?AVSprite@flcody@@")) f |= CF_SPRITE;
                else if (!str_cmp(bn, ".?AVScene@ax@@")) f |= CF_SCENE;
                else if (!str_cmp(bn, ".?AVIBobKi@@")) f |= CF_KI;
                else if (!str_cmp(bn, ".?AVBOB@@")) f |= CF_BOB;
                else if (!str_cmp(bn, ".?AVPowerup@@")) f |= CF_POWERUP;
                else if (!str_cmp(bn, ".?AVBaseBee@@")) f |= CF_BEE;
                else if (!str_cmp(bn, ".?AVIExtrabarView@@")) f |= CF_EXTRABAR;
            }
            c.flags = f;
            return &c;
        }
    }
    return 0;
}
const char* rtti_name(u64 obj) { const ClassInfo* c = class_of(obj); return c ? c->name : 0; }
bool rtti_is(u64 obj, const char* name) {
    const ClassInfo* c = class_of(obj);
    return c && str_cmp(c->name, name) == 0;
}
// ".?AVScene1Level2@@" -> "Scene1Level2"
static void short_name(const char* n, char* out, int cap) {
    if (!n) { out[0] = 0; return; }
    if (str_starts(n, ".?AV") || str_starts(n, ".?AU")) n += 4;
    int i = 0;
    while (n[i] && i < cap - 1 && !(n[i] == '@' && n[i + 1] == '@')) { out[i] = n[i] == '@' ? ':' : n[i]; i++; }
    out[i] = 0;
}

// ------------------------------------------------------------ Sprache des Spiels
static int g_langStable = -1, g_langCand = -1;
static u64 g_langCandSince, g_gameWndSince;
int game_lang_raw() { return g_langStable; }
static void lang_update(u64 t) {
    if (!g_knownExe || !g_gameWnd) return;
    if (!g_gameWndSince) g_gameWndSince = t;
    if (t - g_gameWndSince < 2500) return;
    int v = (int)rdd(g_exeBase + RVA_LANG);
    if (v != 0 && v != 1) return;
    if (v != g_langCand) { g_langCand = v; g_langCandSince = t; return; }
    if (t - g_langCandSince < 1200 || v == g_langStable) return;
    int old = g_langStable;
    g_langStable = v;
    logf("Spielsprache: %s", v == LANG_DE ? "Deutsch" : "Englisch");
    if (old >= 0 && S.modLang == 0) speak(v == LANG_DE ? "Sprache: Deutsch" : "Language: English", false);
}

// ------------------------------------------------------------ Szenengraph
struct NRec { u64 node; int parent; u32 flags; float x, y; int item; int msgbox; bool opaque; };
struct LRec { u64 node; int nrec; char* text; float x, y; int item; int msgbox; bool opaque; };
struct PRec { u64 node; int nrec; int count; int sel; int msgbox; };
static Vec<NRec> g_nodes;
static Vec<LRec> g_labels;
static Vec<PRec> g_panels;
static Vec<int> g_msgboxes;     // Index in g_nodes
static Vec<int> g_stack;
static char* g_textPool;        // Textspeicher je Durchlauf
static int g_textPoolUsed;
static const int TEXT_POOL = 1 << 20;

static char* pool_str(const char* s) {
    int n = (int)strlen(s) + 1;
    if (g_textPoolUsed + n > TEXT_POOL) return 0;
    char* p = g_textPool + g_textPoolUsed; memcpy(p, s, n); g_textPoolUsed += n;
    return p;
}

static bool ends_punct(const char* s) {
    int n = 0; while (s[n]) n++;
    while (n > 0 && s[n - 1] == ' ') n--;
    return n > 0 && (s[n - 1] == '.' || s[n - 1] == '?' || s[n - 1] == '!' || s[n - 1] == ':');
}
static void trim(char* s) {
    // Steuerzeichen zu Leerzeichen, doppelte Leerzeichen weg, Raender weg
    int w = 0; bool sp = true;
    for (int r = 0; s[r]; r++) {
        char c = s[r];
        if ((u8)c < 32) c = ' ';
        if (c == ' ') { if (sp) continue; sp = true; }
        else sp = false;
        s[w++] = c;
    }
    while (w > 0 && s[w - 1] == ' ') w--;
    s[w] = 0;
}

static void rd_chunked(void* dst, u64 src, size_t n) {
    u8* d = (u8*)dst;
    for (size_t o = 0; o < n; o += 256) rd(d + o, src + o, n - o < 256 ? n - o : 256);
}

// ------------------------------------------------------------ Wurzeln: Das Spiel zeichnet seinen Inhalt in RenderTextures;
// der eigentliche Knotenbaum haengt nicht an der laufenden Szene, sondern an Feldern der Szene.
static Vec<u64> g_roots;
static u64 g_rootsFor, g_rootsAt;
static int g_rootsLogged;
static int g_scanBudget;
static bool plausible_ptr(u64 q);
static u64 top_of(u64 n) {
    for (int i = 0; i < 64; i++) {
        u64 p = rdq(n + N_PARENT);
        if (!p) break;
        const ClassInfo* c = class_of(p);
        if (!c || !(c->flags & CF_NODE)) break;
        n = p;
    }
    return n;
}
static void add_root(u64 top, const char* how, u64 off, bool logIt) {
    for (int i = 0; i < g_roots.n; i++) if (g_roots[i] == top) return;
    if (g_roots.n >= 32) return;
    g_roots.push(top);
    if (logIt) {
        char sn[100]; short_name(rtti_name(top), sn, sizeof(sn));
        plog("diagnose", "Wurzel %d: %s+%x -> %s %p", g_roots.n - 1, how, (unsigned)off, sn, (void*)top);
    }
}
static void scan_for_nodes(u64 obj, int bytes, int depth, const char* how, bool logIt) {
    if (--g_scanBudget < 0) return;
    u64* buf = (u64*)mem_alloc(bytes + 32);
    rd_chunked(buf, obj, bytes + 24);
    for (int off = 0; off < bytes; off += 8) {
        u64 q = buf[off / 8];
        if (!plausible_ptr(q) || in_image(q) || q == obj) continue;
        const ClassInfo* ci = class_of(q);
        if (ci) {
            if (ci->flags & CF_NODE) {
                u64 top = top_of(q);
                if (top != g_roots[0]) add_root(top, how, off, logIt);
            } else if (depth < 2) {
                char h[160]; char sn[100]; short_name(ci->name, sn, sizeof(sn));
                fmt(h, sizeof(h), "%s+%x>%s", how, off, sn);
                scan_for_nodes(q, 0x400, depth + 1, h, logIt);
            }
            continue;
        }
        // std::vector<Node*>
        u64 e = buf[off / 8 + 1], c = buf[off / 8 + 2];
        bool isVec = plausible_ptr(e) && plausible_ptr(c) && q <= e && e <= c && (e - q) % 8 == 0 && (e - q) / 8 >= 1 && (e - q) / 8 <= 64;
        if (!isVec && depth == 0) {
            // Zeiger auf Strukturen ohne Vtable (z. B. GameSceneContext bei Szene+0x368) flach durchsuchen
            char h[160]; fmt(h, sizeof(h), "%s+%x>*", how, off);
            scan_for_nodes(q, 0x200, 2, h, logIt);
            continue;
        }
        if (isVec) {
            int cnt = (int)((e - q) / 8);
            u64 el[64]; rd_chunked(el, q, cnt * 8);
            const ClassInfo* fi = class_of(el[0]);
            if (fi && (fi->flags & CF_NODE)) {
                for (int i = 0; i < cnt; i++) {
                    const ClassInfo* x = class_of(el[i]);
                    if (x && (x->flags & CF_NODE)) { u64 top = top_of(el[i]); if (top != g_roots[0]) add_root(top, how, off, logIt); }
                }
                off += 16;
            }
        }
    }
    mem_free(buf);
}
static void find_roots(u64 scene, u64 t) {
    bool newScene = scene != g_rootsFor;
    if (!newScene && t - g_rootsAt < 1500) return;
    int before = g_roots.n;
    g_roots.clear();
    g_roots.push(scene);
    g_scanBudget = 800;
    bool logIt = newScene || g_rootsLogged < 3;
    if (logIt) { char sn[100]; short_name(rtti_name(scene), sn, sizeof(sn)); plog("diagnose", "== Wurzelsuche %s ==", sn); }
    scan_for_nodes(scene, 0x1000, 0, "Szene", logIt);
    if (logIt) g_rootsLogged++;
    if (newScene) g_rootsLogged = 0;
    if (!newScene && g_roots.n != before) plog("diagnose", "Wurzeln jetzt %d (vorher %d)", g_roots.n, before);
    g_rootsFor = scene; g_rootsAt = t;
}

static void walk_root(u64 root) {
    NRec r; memset(&r, 0, sizeof(r));
    r.node = root; r.parent = -1; r.item = -1; r.msgbox = -1; r.opaque = true;
    g_nodes.push(r);
    g_stack.push(g_nodes.n - 1);
    char buf[2048];
    while (g_stack.n && g_nodes.n < 12000) {
        int idx = g_stack[g_stack.n - 1]; g_stack.n--;
        NRec cur = g_nodes[idx];
        const ClassInfo* ci = class_of(cur.node);
        if (!ci || !(ci->flags & CF_NODE)) continue;
        if (!rdb(cur.node + N_VISIBLE)) continue;
        u8 op = rdb(cur.node + N_DISP_OPACITY);
        g_nodes[idx].flags = ci->flags;
        g_nodes[idx].opaque = cur.opaque && op > 0;
        g_nodes[idx].x = cur.x + rdf(cur.node + N_POS_X);
        g_nodes[idx].y = cur.y + rdf(cur.node + N_POS_Y);
        NRec me = g_nodes[idx];
        if (ci->flags & CF_ITEMBASE) me.item = idx;
        if (ci->flags & CF_MSGBOX) { me.msgbox = idx; g_msgboxes.push(idx); }
        g_nodes[idx].item = me.item; g_nodes[idx].msgbox = me.msgbox;
        if (ci->flags & CF_LABEL) {
            if (rd_stdstring(cur.node + LABEL_TEXT, buf, sizeof(buf))) {
                trim(buf);
                if (buf[0]) {
                    LRec l; l.node = cur.node; l.nrec = idx; l.text = pool_str(buf); l.x = me.x; l.y = me.y;
                    l.item = me.item; l.msgbox = me.msgbox; l.opaque = me.opaque;
                    if (l.text) g_labels.push(l);
                }
            }
        }
        if (ci->flags & CF_PANEL) {
            u64 b = rdq(cur.node + MP_ITEMS), e = rdq(cur.node + MP_ITEMS + 8);
            int cnt = (b && e >= b && (e - b) % 8 == 0 && (e - b) / 8 <= 128) ? (int)((e - b) / 8) : 0;
            PRec p; p.node = cur.node; p.nrec = idx; p.count = cnt; p.sel = (int)rdd(cur.node + MP_SELECTED); p.msgbox = me.msgbox;
            if (cnt > 0) g_panels.push(p);
        }
        u64 b = rdq(cur.node + N_CHILDREN), e = rdq(cur.node + N_CHILDREN + 8);
        if (!b || e < b || (e - b) % 8 || (e - b) / 8 > 4000) continue;
        int cnt = (int)((e - b) / 8);
        u64* ch = (u64*)mem_alloc(cnt * 8 + 8);
        rd_chunked(ch, b, cnt * 8);
        for (int i = cnt - 1; i >= 0; i--) {
            if (!ch[i]) continue;
            NRec c; c.node = ch[i]; c.parent = idx; c.flags = 0; c.x = me.x; c.y = me.y; c.item = me.item; c.msgbox = me.msgbox; c.opaque = me.opaque;
            g_nodes.push(c);
            g_stack.push(g_nodes.n - 1);
        }
        mem_free(ch);
    }
}
static void walk(u64 scene) {
    g_nodes.clear(); g_labels.clear(); g_panels.clear(); g_msgboxes.clear(); g_stack.clear();
    g_textPoolUsed = 0;
    if (!scene) return;
    find_roots(scene, now_ms());
    for (int i = 0; i < g_roots.n; i++) walk_root(g_roots[i]);
}
static bool is_ancestor(int anc, int idx) {
    for (int i = idx; i >= 0; i = g_nodes[i].parent) if (i == anc) return true;
    return false;
}

// ------------------------------------------------------------ Szenen
enum SceneKind { SK_NONE, SK_STAGE, SK_INTRO, SK_OUTRO, SK_COPYRIGHT, SK_ATTRACT, SK_CREDITS, SK_RESULT, SK_HIGHSCORE, SK_HOWTO, SK_LOADER, SK_OTHER };
static u64 g_scene;
static char g_sceneName[100];
static int g_sceneKind;
static u64 g_sceneSince;
static bool g_inTransition;

static int scene_kind(const char* sn) {
    if (!sn[0]) return SK_NONE;
    if (str_starts(sn, "Scene") && is_digit(sn[5])) return SK_STAGE;
    if (!str_cmp(sn, "SceneBonusUnderground")) return SK_STAGE;
    if (!str_cmp(sn, "SceneIntro")) return SK_INTRO;
    if (!str_cmp(sn, "SceneOutro")) return SK_OUTRO;
    if (!str_cmp(sn, "SceneCopyrights") || !str_cmp(sn, "SceneMemoryTest") || !str_cmp(sn, "EmptyScene")) return SK_COPYRIGHT;
    if (!str_cmp(sn, "AttractModeScene")) return SK_ATTRACT;
    if (!str_cmp(sn, "SceneCredits") || !str_cmp(sn, "SceneLicences")) return SK_CREDITS;
    if (str_starts(sn, "ResultScene")) return SK_RESULT;
    if (!str_cmp(sn, "SceneHighscore")) return SK_HIGHSCORE;
    if (!str_cmp(sn, "SceneHowToPlay")) return SK_HOWTO;
    if (!str_cmp(sn, "SceneLoader")) return SK_LOADER;
    return SK_OTHER;
}
static void announce_scene(const char* sn, int kind) {
    Str o; o.init();
    bool de = mod_lang() == LANG_DE;
    if (kind == SK_STAGE) {
        // Scene<N>Level<M>, Scene<N>Bonus<M>, Scene<N>Bonus, Scene4Intro, SceneBonusUnderground
        if (!str_cmp(sn, "SceneBonusUnderground")) o.add(de ? "Bonuslevel im Untergrund" : "Underground bonus stage");
        else {
            int scene = sn[5] - '0';
            const char* rest = sn + 6;
            static const char* const wDe[] = {"", "Wiese", "Teich", "Kanalisation", "Cyber", "Versteck"};
            static const char* const wEn[] = {"", "Meadow", "Pond", "Sewers", "Cyber", "Lair"};
            o.addf(de ? "Szene %d" : "Scene %d", scene);
            if (scene >= 1 && scene <= 5) o.addf(", %s", de ? wDe[scene] : wEn[scene]);
            if (str_starts(rest, "Level")) o.addf(", Level %s", rest + 5);
            else if (str_starts(rest, "Bonus")) { o.add(de ? ", Bonuslevel" : ", bonus stage"); if (rest[5]) o.addf(" %s", rest + 5); }
            else if (str_starts(rest, "Intro")) o.add(de ? ", Einleitung" : ", intro");
        }
        play(SND_STAGE_START);
    } else if (kind == SK_RESULT) o.add(de ? "Ergebnis" : "Results");
    else if (kind == SK_HIGHSCORE) o.add(de ? "Bestenliste" : "High scores");
    else if (kind == SK_CREDITS) o.add(!str_cmp(sn, "SceneLicences") ? (de ? "Lizenzen. F2 liest den Bildschirm." : "Licences. F2 reads the screen.") : (de ? "Mitwirkende. F2 liest den Bildschirm." : "Credits. F2 reads the screen."));
    else if (kind == SK_HOWTO) o.add(de ? "Spielanleitung" : "How to play");
    else if (kind == SK_OUTRO) o.add(de ? "Abspann" : "Ending");
    else if (kind == SK_ATTRACT) o.add(de ? "Vorfuehrung" : "Demo");
    if (o.n) speak(o.c(), true);
    o.free_();
}

// ------------------------------------------------------------ Menues
static u64 g_mPanel, g_mItem;
static int g_mSel = -2, g_mCount;
static char g_mText[512], g_mValue[256], g_mTitle[512], g_mMsg[1024];
static u64 g_titleLabel, g_msgLabel;
static bool g_activeIsMsgbox;
static Str g_lastMenuSpeech;
static u64 g_lastMenuChange;

static void item_text(u64 item, int itemRec, char* out, int cap, char* val, int vcap, bool* enabled) {
    out[0] = 0; val[0] = 0;
    const ClassInfo* ci = class_of(item);
    *enabled = rdb(item + MI_ENABLED) != 0;
    if (ci && (ci->flags & CF_ITEM)) rd_stdstring(item + MI_TEXT, out, cap);
    rd_stdstring(item + MI_VALUE, val, vcap);
    trim(out); trim(val);
    if (ci && (ci->flags & CF_RANGE) && !val[0]) fmt(val, vcap, "%d", (int)rdd(item + MR_VAL));
    // Englische Schwierigkeitswerte des Spiels eindeutschen
    if (game_lang() == LANG_DE) {
        if (!str_cmp(val, "Practice")) fmt(val, vcap, "Training");
        else if (!str_cmp(val, "Easy")) fmt(val, vcap, "Leicht");
        else if (!str_cmp(val, "Hard")) fmt(val, vcap, "Schwer");
    }
    // Spielstaende: ein Eintrag mit drei Feldern, Auswahl +0x768, Feld i bei +0x378 + i*0x150
    if (ci && str_find(ci->name, "MenuItemSaveSlots")) {
        int slot = (int)rdd(item + 0x768);
        if (slot >= 0 && slot < 3) {
            bool de = game_lang() == LANG_DE;
            Str d; d.init();
            int xs = 0;
            u64 sb = item + 0x378 + (u64)slot * 0x150;
            for (int off = 0; off < 0x150; off += 8) {
                u64 q = rdq(sb + off);
                const ClassInfo* lc = class_of(q);
                if (!lc || !(lc->flags & CF_LABEL) || !rdb(q + N_VISIBLE)) continue;
                char t[200]; if (!rd_stdstring(q + LABEL_TEXT, t, sizeof(t))) continue; trim(t);
                if (!t[0]) continue;
                if (d.n) d.add(", ");
                if (t[0] == 'x' && is_digit(t[1])) { d.addf(xs == 0 ? (de ? "Leben %s" : "lives %s") : (de ? "Continues %s" : "continues %s"), t + 1); xs++; }
                else d.add(t);
            }
            fmt(out, cap, de ? "Spielstand %d von 3" : "Save slot %d of 3", slot + 1);
            fmt(val, vcap, "%s", d.n ? d.c() : (de ? "leer" : "empty"));
            d.free_();
            return;
        }
    }
    if (!out[0]) {
        // Ersatz: Texte der Labels unterhalb des Eintrags
        Str s; s.init();
        for (int i = 0; i < g_labels.n; i++) {
            LRec& l = g_labels[i];
            if (l.item < 0 || g_nodes[l.item].node != item) continue;
            if (s.n) s.add(", ");
            s.add(l.text);
        }
        int n = s.n < cap - 1 ? s.n : cap - 1;
        memcpy(out, s.c(), n); out[n] = 0;
        s.free_();
    }
}
static void compose_item(Str* o, const char* text, const char* val, bool enabled, int pos, int count) {
    bool de = game_lang() == LANG_DE;
    o->add(text);
    if (val[0] && str_cmp(val, text) != 0) {
        size_t n = strlen(text);
        if (n && text[n - 1] == ':') o->addf(" %s", val);
        else if (n) o->addf(": %s", val);
        else o->add(val);
    }
    if (!enabled) o->add(de ? ", nicht verfuegbar" : ", unavailable");
    if (S.menuPosition && count > 1 && pos > 0) o->addf(de ? ", %d von %d" : ", %d of %d", pos, count);
}

static int choose_active_panel() {
    int best = -1;
    for (int i = 0; i < g_panels.n; i++) {
        PRec& p = g_panels[i];
        if (p.sel < 0 || p.sel >= p.count) continue;
        if (!g_nodes[p.nrec].opaque) continue;
        if (best >= 0 && g_panels[best].msgbox >= 0 && p.msgbox < 0) continue;   // Meldungen haben Vorrang
        best = i;
    }
    return best;
}

static void find_title(int panelIdx, char* out, int cap, u64* labelNode) {
    out[0] = 0; *labelNode = 0;
    PRec& p = g_panels[panelIdx];
    int anc = g_nodes[p.nrec].parent;
    for (int lvl = 0; lvl < 2 && anc >= 0 && !out[0]; lvl++) {
        float bestY = -1e30f; int best = -1;
        for (int i = 0; i < g_labels.n; i++) {
            LRec& l = g_labels[i];
            if (l.item >= 0 || l.msgbox >= 0 || !l.opaque) continue;
            if (!is_ancestor(anc, l.nrec)) continue;
            if (strlen(l.text) < 2) continue;
            bool digits = true; for (const char* c = l.text; *c; c++) if (!is_digit(*c) && *c != ' ') { digits = false; break; }
            if (digits) continue;
            if (l.y > bestY) { bestY = l.y; best = i; }
        }
        if (best >= 0) { fmt(out, cap, "%s", g_labels[best].text); *labelNode = g_labels[best].node; }
        anc = g_nodes[anc].parent;
    }
}

static void menu_say(const char* text, bool interrupt) {
    g_lastMenuSpeech.set(text);
    speak_game(text, interrupt);
}

static bool menu_update(u64 t, bool* spoke) {
    *spoke = false;
    int ai = choose_active_panel();
    if (ai < 0) {
        if (g_mPanel) { if (S.verbose) plog("menue", "Menue geschlossen"); }
        g_mPanel = 0; g_mItem = 0; g_mSel = -2; g_titleLabel = 0; g_msgLabel = 0; g_activeIsMsgbox = false;
        return false;
    }
    PRec& p = g_panels[ai];
    g_activeIsMsgbox = p.msgbox >= 0;
    u64 item = rdq(rdq(p.node + MP_ITEMS) + (u64)p.sel * 8);
    char text[512], val[256]; bool en = true;
    item_text(item, -1, text, sizeof(text), val, sizeof(val), &en);
    // Position nur ueber auswaehlbare Eintraege zaehlen
    int pos = 0, count = 0;
    u64 b = rdq(p.node + MP_ITEMS);
    for (int i = 0; i < p.count; i++) {
        u64 it = rdq(b + (u64)i * 8);
        if (!it || !rdb(it + MI_ENABLED) || !rdb(it + N_VISIBLE)) continue;
        count++;
        if (i == p.sel) pos = count;
    }
    if (!S.readMenus) { g_mPanel = p.node; g_mSel = p.sel; g_mItem = item; return true; }
    bool newPanel = p.node != g_mPanel;
    Str o; o.init();
    if (newPanel) {
        char title[512]; u64 tl;
        g_msgLabel = 0; g_mMsg[0] = 0;
        if (p.msgbox >= 0) {
            u64 mb = g_nodes[p.msgbox].node;
            u64 tlab = rdq(mb + MB_TEXT);
            const ClassInfo* ci = class_of(tlab);
            if (ci && (ci->flags & CF_LABEL)) { rd_stdstring(tlab + LABEL_TEXT, g_mMsg, sizeof(g_mMsg)); trim(g_mMsg); g_msgLabel = tlab; }
            if (!g_mMsg[0]) {
                for (int i = 0; i < g_labels.n; i++) if (g_labels[i].msgbox == p.msgbox && g_labels[i].item < 0) { fmt(g_mMsg, sizeof(g_mMsg), "%s", g_labels[i].text); g_msgLabel = g_labels[i].node; break; }
            }
            if (g_mMsg[0]) o.addf(ends_punct(g_mMsg) ? "%s " : "%s. ", g_mMsg);
            g_titleLabel = 0;
        } else {
            find_title(ai, title, sizeof(title), &tl);
            g_titleLabel = tl;
            if (title[0] && str_cmp(title, g_mTitle) != 0) o.addf(ends_punct(title) ? "%s " : "%s. ", title);
            fmt(g_mTitle, sizeof(g_mTitle), "%s", title);
        }
        compose_item(&o, text, val, en, pos, count);
        menu_say(o.c(), true);
        *spoke = true;
        {
            char cn[100]; short_name(rtti_name(item), cn, sizeof(cn));
            char id[64]; rd_stdstring(item + MI_ID, id, sizeof(id));
            plog("menue", "Neues Menue %p (%d Eintraege, Auswahl %d, Meldung %d): %s  [%s %s]", (void*)p.node, p.count, p.sel, p.msgbox >= 0, o.c(), cn, id);
        }
    } else if (p.sel != g_mSel || item != g_mItem) {
        compose_item(&o, text, val, en, pos, count);
        if (S.clickTone) play(SND_CLICK);
        menu_say(o.c(), true);
        *spoke = true;
        if (S.verbose) { char id[64]; rd_stdstring(item + MI_ID, id, sizeof(id)); plog("menue", "Auswahl %d: %s [%s]", p.sel, o.c(), id); }
    } else if (str_cmp(val, g_mValue) != 0 || str_cmp(text, g_mText) != 0) {
        if (str_cmp(text, g_mText) != 0) compose_item(&o, text, val, en, 0, 0);
        else o.add(val);
        if (o.n) { menu_say(o.c(), true); *spoke = true; }
        if (S.verbose) plog("menue", "Wert: %s", o.c());
    }
    o.free_();
    g_mPanel = p.node; g_mSel = p.sel; g_mItem = item; g_mCount = count;
    fmt(g_mText, sizeof(g_mText), "%s", text); fmt(g_mValue, sizeof(g_mValue), "%s", val);
    g_lastMenuChange = t;
    return true;
}

// ------------------------------------------------------------ Bildschirmtexte
struct LT { u64 node; u32 hash; u64 changedAt, lastSeen, annAt; u32 annHash; int changes; u64 winStart, mutedUntil; bool pending, seenNow, visPrev; };
static LT* g_lt;          // 4096
static int g_ltN;
struct Recent { u32 hash; u64 at; };
static Recent g_recent[32];
static int g_recentPos;

static u32 hash_str(const char* s) { u32 h = 2166136261u; for (; *s; s++) { h ^= (u8)*s; h *= 16777619u; } return h; }
static LT* lt_get(u64 node, bool create) {
    for (int i = 0; i < g_ltN; i++) if (g_lt[i].node == node) return &g_lt[i];
    if (!create) return 0;
    if (g_ltN >= 4096) {
        // aelteste Eintraege entfernen
        int w = 0; u64 t = now_ms();
        for (int i = 0; i < g_ltN; i++) if (t - g_lt[i].lastSeen < 5000) g_lt[w++] = g_lt[i];
        g_ltN = w;
        if (g_ltN >= 4096) return 0;
    }
    LT& e = g_lt[g_ltN++]; memset(&e, 0, sizeof(e)); e.node = node;
    return &e;
}
static int digit_percent(const char* s) {
    int d = 0, n = 0;
    for (; *s; s++) { if (*s == ' ') continue; n++; if (is_digit(*s)) d++; }
    return n ? d * 100 / n : 0;
}
static bool recently_said(u32 h, u64 t, u64 window) {
    for (int i = 0; i < 32; i++) if (g_recent[i].hash == h && t - g_recent[i].at < window) return true;
    return false;
}
static void remember(u32 h, u64 t) { g_recent[g_recentPos].hash = h; g_recent[g_recentPos].at = t; g_recentPos = (g_recentPos + 1) & 31; }

struct Cand { const char* text; float x, y; };
static void texts_update(u64 t, bool menuSpoke, bool menuActive) {
    for (int i = 0; i < g_ltN; i++) g_lt[i].seenNow = false;
    bool stageStart = g_sceneKind == SK_STAGE && t - g_sceneSince < 1500;
    for (int i = 0; i < g_labels.n; i++) {
        LRec& l = g_labels[i];
        if (l.item >= 0 || !l.opaque) continue;
        if (l.msgbox >= 0 && g_activeIsMsgbox) continue;   // Meldung wird mit dem Menue gesagt
        if (l.node == g_titleLabel || l.node == g_msgLabel) continue;
        LT* e = lt_get(l.node, true);
        if (!e) continue;
        u32 h = hash_str(l.text);
        e->seenNow = true; e->lastSeen = t;
        if (!e->visPrev) { e->pending = true; e->changedAt = t; e->hash = h; }
        else if (h != e->hash) {
            e->hash = h; e->changedAt = t; e->pending = true;
            if (t - e->winStart > 3000) { e->winStart = t; e->changes = 0; }
            if (++e->changes > 4) e->mutedUntil = t + 10000;
        }
        if (stageStart) e->pending = false;   // Anzeige des Spiels beim Levelstart nicht vorlesen
    }
    Vec<Cand> cands; cands.init();
    for (int i = 0; i < g_ltN; i++) {
        LT& e = g_lt[i];
        e.visPrev = e.seenNow;
        if (!e.seenNow || !e.pending) continue;
        if (t - e.changedAt < 350) continue;     // warten, bis der Text stabil ist
        e.pending = false;
        if (t < e.mutedUntil) continue;
        // Text holen
        const LRec* l = 0;
        for (int k = 0; k < g_labels.n; k++) if (g_labels[k].node == e.node) { l = &g_labels[k]; break; }
        if (!l) continue;
        const char* s = l->text;
        if (e.annHash == e.hash && t - e.annAt < 60000) continue;   // dasselbe Feld, derselbe Text (Blinken)
        // Filter je Szene
        int k = g_sceneKind;
        if (k == SK_COPYRIGHT || k == SK_ATTRACT || k == SK_CREDITS || k == SK_LOADER) continue;
        bool story = (k == SK_INTRO || k == SK_OUTRO) && !menuActive && strlen(s) > 25;
        if (story ? !S.readStory : !S.readTexts) continue;
        if (k == SK_STAGE && digit_percent(s) > 30) continue;
        if (digit_percent(s) == 100 && strlen(s) > 3) continue;   // reine Zaehler
        if (recently_said(e.hash, t, 3000)) continue;
        e.annHash = e.hash; e.annAt = t;
        remember(e.hash, t);
        Cand c; c.text = s; c.x = l->x; c.y = l->y;
        cands.push(c);
    }
    if (cands.n) {
        // oben nach unten, links nach rechts
        for (int i = 1; i < cands.n; i++) {
            Cand c = cands[i]; int j = i - 1;
            while (j >= 0 && (cands[j].y < c.y - 4 || (fabsf_(cands[j].y - c.y) <= 4 && cands[j].x > c.x))) { cands[j + 1] = cands[j]; j--; }
            cands[j + 1] = c;
        }
        Str o; o.init();
        for (int i = 0; i < cands.n && i < 12; i++) { if (o.n) o.add(". "); o.add(cands[i].text); }
        speak_game(o.c(), !menuSpoke && !speech_busy());
        if (S.verbose) plog("texte", "%s", o.c());
        o.free_();
    }
    cands.free_();
    // alte Eintraege aufraeumen
    if (g_ltN > 2000) {
        int w = 0;
        for (int i = 0; i < g_ltN; i++) if (t - g_lt[i].lastSeen < 5000) g_lt[w++] = g_lt[i];
        g_ltN = w;
    }
}

// ------------------------------------------------------------ Diagnose: Spielobjekte in der Stage finden
struct Path { int depth; u64 off[3]; };
static Path g_playerPath, g_extraPath;
static bool g_playerFound, g_extraFound;
static u64 g_censusDoneFor;
static int g_censusLines;
static u8 g_prevDump[0x400];
static bool g_havePrevDump;

static bool plausible_ptr(u64 q) { return q > 0x10000 && q < 0x7FFFFFFFFFFFull && (q & 7) == 0; }

static void census_obj(u64 obj, int depth, Path path, int scanBytes, bool logIt) {
    if (g_censusLines > 600) return;
    u64* buf = (u64*)mem_alloc(scanBytes + 32);
    rd_chunked(buf, obj, scanBytes + 24);
    for (int off = 0; off < scanBytes; off += 8) {
        u64 q = buf[off / 8];
        if (!plausible_ptr(q)) continue;
        if (in_image(q)) continue;
        Path np = path; np.off[depth] = off; np.depth = depth + 1;
        const ClassInfo* ci = class_of(q);
        if (ci) {
            char sn[100]; short_name(ci->name, sn, sizeof(sn));
            bool isNode = (ci->flags & CF_NODE) != 0;
            if (logIt && (!isNode || depth == 0)) { plog("diagnose", "%*s+%x -> %s %p", depth * 2, "", off, sn, (void*)q); g_censusLines++; }
            if (!g_playerFound && (str_ends(sn, "Bee") || !str_cmp(sn, "Player"))) { g_playerPath = np; g_playerFound = true; plog("diagnose", "Spielerpfad gefunden: Tiefe %d", np.depth); }
            if (!g_extraFound && str_starts(sn, "ExtrabarView")) { g_extraPath = np; g_extraFound = true; plog("diagnose", "Extraleiste gefunden: Tiefe %d", np.depth); }
            if (depth < 1 && !isNode && !(ci->flags & CF_SCENE)) census_obj(q, depth + 1, np, 0x600, logIt);
            continue;
        }
        // std::vector<T*>?
        u64 e = buf[off / 8 + 1], c = buf[off / 8 + 2];
        if (plausible_ptr(e) && plausible_ptr(c) && q <= e && e <= c && (e - q) % 8 == 0 && (e - q) / 8 >= 1 && (e - q) / 8 <= 4096) {
            u64 first = rdq(q);
            const ClassInfo* fi = class_of(first);
            if (fi) {
                char sn[100]; short_name(fi->name, sn, sizeof(sn));
                if (logIt) { plog("diagnose", "%*s+%x -> vector[%d] von %s", depth * 2, "", off, (int)((e - q) / 8), sn); g_censusLines++; }
                off += 16;
            }
        }
    }
    mem_free(buf);
}
static u64 follow(u64 base, const Path& p) {
    u64 o = base;
    for (int i = 0; i < p.depth; i++) { o = rdq(o + p.off[i]); if (!o) return 0; }
    return o;
}
static void census(u64 stage, bool logIt) {
    g_censusLines = 0;
    g_playerFound = g_extraFound = false;
    if (logIt) { char sn[100]; short_name(rtti_name(stage), sn, sizeof(sn)); plog("diagnose", "== Bestandsaufnahme %s %p ==", sn, (void*)stage); }
    Path p; memset(&p, 0, sizeof(p));
    census_obj(stage, 0, p, 0x3000, logIt);
    if (logIt) plog("diagnose", "== Ende (%d Zeilen), Spieler %s, Extraleiste %s ==", g_censusLines, g_playerFound ? "gefunden" : "nicht gefunden", g_extraFound ? "gefunden" : "nicht gefunden");
}

static void dump_player(const char* why) {
    if (!g_playerFound || g_sceneKind != SK_STAGE) return;
    u64 pl = follow(g_scene, g_playerPath);
    if (!pl) return;
    u8 cur[0x400]; rd(cur, pl, sizeof(cur));
    char sn[100]; short_name(rtti_name(pl), sn, sizeof(sn));
    plog("spieler", "== %s: %s %p  pos %.1f/%.1f hp %d aktiv %d ==", why, sn, (void*)pl, (double)rdf(pl + SP_X), (double)rdf(pl + SP_Y), (int)rdd(pl + SP_HP), (int)rdb(pl + SP_ACTIVE));
    Str o; o.init();
    for (int off = 0; off < 0x400; off += 16) {
        bool diff = g_havePrevDump && memcmp(cur + off, g_prevDump + off, 16) != 0;
        o.clear(); o.addf("%c%03x:", diff ? '*' : ' ', off);
        for (int i = 0; i < 16; i++) o.addf(" %02x", cur[off + i]);
        plog_raw("spieler", o.c());
    }
    o.free_();
    memcpy(g_prevDump, cur, sizeof(cur)); g_havePrevDump = true;
}

static int g_lastExtraIdx = -99;
static u64 g_lastPlayerLog;
static void stage_watch(u64 t) {
    if (g_sceneKind != SK_STAGE) return;
    if (g_censusDoneFor != g_scene && t - g_sceneSince > 3000) {
        g_censusDoneFor = g_scene;
        census(g_scene, true);
        g_lastExtraIdx = -99;
    }
    if (g_extraFound) {
        u64 v = follow(g_scene, g_extraPath);
        u64 model = v ? rdq(v + 8) : 0;
        if (model) {
            int idx = (int)rdd(model + 0x50);
            if (idx != g_lastExtraIdx) {
                plog("ereignisse", "Extraleiste: Auswahl %d (vorher %d)", idx, g_lastExtraIdx);
                g_lastExtraIdx = idx;
            }
        }
    }
    if (S.verbose && g_playerFound && t - g_lastPlayerLog > 500) {
        g_lastPlayerLog = t;
        u64 pl = follow(g_scene, g_playerPath);
        if (pl) plog("bewegung", "Spieler %.1f/%.1f hp %d aktiv %d f168 %d f170 %d", (double)rdf(pl + SP_X), (double)rdf(pl + SP_Y), (int)rdd(pl + SP_HP), (int)rdb(pl + SP_ACTIVE), (int)rdd(pl + 0x168), (int)rdd(pl + 0x170));
    }
}

static bool g_menuActive;
// ============================================================ Hilfen im Level
// Stage-Felder (apidya.exe 6a8ef55f): Bee +0x808 (Spieler 2 +0x810), BOB-Vektoren +0x548/+0x718, Trainer-Objekt +0x398
static const u64 ST_BEE = 0x808, ST_CHEATS = 0x398;
static const u64 CH_GODMODE = 0x158, CH_NOBKG = 0x159;
static const u64 SP_NODE = 0xe0;               // flcody::Sprite -> ax-Knoten
static const u64 BOB_ACTIVE = 0x168, BOB_HP = 0x148, BOB_NODE = 0x3e0;
static const u64 SCHED_TIMESCALE = 0x28, DIR_SCHEDULER = 0xa8;
static const u64 N_SCALE_X = 0x48, N_SCALE_Y = 0x4c;
static const u64 SP_W = 0x64, SP_H = 0x68;            // flcody::Sprite Kollisionsgroesse (Position = linke obere Ecke, y nach oben)
static const u64 BOB_W = 0x8c, BOB_W2 = 0x94;          // BOB Kollisionsgroesse (Grafikmodus 2: +0x94)
static const u64 ST_CONFIG_MODE = 0x108;               // rdq(Stage+0x398)+0x108 Grafikmodus
static const u64 ST_HUDS = 0x840;                      // Stage+0x840 -> Hud-Verwaltung -> vector<Hud*>; Hud+0x38 Modell, +0x40 Extraleiste
static const float VIEW_W = 1280.0f, VIEW_H = 720.0f;  // logische Spielflaeche
static const int HP_SOLID = 100000;                    // Energie ab hier: unzerstoerbar (Kulisse, Hindernis)

static bool world_pos(u64 node, float* ox, float* oy, float* psx = 0, float* psy = 0) {
    u64 chain[40]; int n = 0;
    for (u64 c = node; c && n < 40; c = rdq(c + N_PARENT)) {
        const ClassInfo* ci = class_of(c);
        if (!ci || !(ci->flags & CF_NODE)) { if (n == 0) return false; break; }
        chain[n++] = c;
    }
    float x = 0, y = 0, sx = 1, sy = 1;
    for (int i = n - 1; i >= 0; i--) {
        float lx = rdf(chain[i] + N_POS_X), ly = rdf(chain[i] + N_POS_Y);
        if (lx != lx || ly != ly) return false;
        x += sx * lx; y += sy * ly;
        if (i == 0) { if (psx) *psx = sx; if (psy) *psy = sy; }
        float ksx = rdf(chain[i] + N_SCALE_X), ksy = rdf(chain[i] + N_SCALE_Y);
        if (ksx > 0.01f && ksx < 100) sx *= ksx;
        if (ksy > 0.01f && ksy < 100) sy *= ksy;
    }
    *ox = x; *oy = y;
    return true;
}
static bool node_shown(u64 node) {
    for (int i = 0; node && i < 40; i++, node = rdq(node + N_PARENT)) {
        if (!rdb(node + N_VISIBLE)) return false;
    }
    return true;
}

struct Obj { u64 p; float x, y; int hp; int kind; char name[40]; };   // kind: 0 Gegner, 1 Geschoss, 2 Boss, 3 Extra, 4 unzerstoerbar
static float size_ok(float v) { return (v == v && v > 0 && v < 2000) ? v : 0; }
static Vec<Obj> g_objs;
static Vec<u64> g_bobLists;     // Offsets in der Stage
static Vec<u64> g_powerLists;
static Vec<u64> g_sprLists;     // Vektoren mit reinen flcody::Sprite (Extras, Effekte)
static u64 g_listsFor, g_listsAt;
static int g_kiOff = -1;        // Offset des IBobKi-Zeigers im BOB
static u64 g_kiSearchAt;

static void find_lists(u64 stage, u64 t) {
    if (stage == g_listsFor && t - g_listsAt < 3000) return;
    bool fresh = stage != g_listsFor;
    g_listsFor = stage; g_listsAt = t;
    g_bobLists.clear(); g_powerLists.clear(); g_sprLists.clear();
    u64* buf = (u64*)mem_alloc(0x1000 + 32);
    rd_chunked(buf, stage, 0x1000 + 24);
    for (int off = 0x300; off < 0x1000; off += 8) {
        u64 b = buf[off / 8], e = buf[off / 8 + 1], c = buf[off / 8 + 2];
        if (!plausible_ptr(b) || !plausible_ptr(e) || !plausible_ptr(c) || b > e || e > c || (e - b) % 8 || (e - b) / 8 > 1024) continue;
        int cnt = (int)((e - b) / 8);
        if (!cnt) continue;
        bool hasBob = false, hasPow = false, hasSpr = false;
        for (int i = 0; i < cnt && i < 12; i++) {
            const ClassInfo* ci = class_of(rdq(b + (u64)i * 8));
            if (!ci) continue;
            if (ci->flags & CF_BOB) hasBob = true;
            if (ci->flags & CF_POWERUP) hasPow = true;
            if ((ci->flags & CF_SPRITE) && !(ci->flags & (CF_BOB | CF_BEE))) hasSpr = true;
        }
        if (hasBob) g_bobLists.push((u64)off);
        if (hasPow) g_powerLists.push((u64)off);
        if (hasSpr && !hasBob && g_sprLists.n < 16) g_sprLists.push((u64)off);
        if (hasBob || hasPow || hasSpr) {
            if (fresh) plog("diagnose", "Objektliste Stage+%x: %d Eintraege%s%s%s", off, cnt, hasBob ? " BOB" : "", hasPow ? " Powerup" : "", hasSpr && !hasBob ? " Sprite" : "");
            off += 16;
        }
    }
    mem_free(buf);
}

static const char* ki_name(u64 bob, char* out, int cap) {
    out[0] = 0;
    if (g_kiOff < 0) return out;
    u64 k = rdq(bob + g_kiOff);
    const ClassInfo* ci = class_of(k);
    if (ci && (ci->flags & CF_KI)) short_name(ci->name, out, cap);
    return out;
}
static void find_ki_offset(u64 bob, u64 t) {
    if (g_kiOff >= 0 || t - g_kiSearchAt < 500) return;
    g_kiSearchAt = t;
    for (int off = 8; off < 0x600; off += 8) {
        u64 q = rdq(bob + off);
        if (!plausible_ptr(q) || in_image(q)) continue;
        const ClassInfo* ci = class_of(q);
        if (ci && (ci->flags & CF_KI)) {
            g_kiOff = off;
            char sn[100]; short_name(ci->name, sn, sizeof(sn));
            plog("diagnose", "Gegner-KI im BOB bei +%x gefunden (%s)", off, sn);
            return;
        }
    }
}
static bool name_has(const char* n, const char* w) { return str_find(n, w) != 0; }
static bool is_projectile_name(const char* n) {
    return name_has(n, "bullet") || name_has(n, "shot") || name_has(n, "laser") || name_has(n, "fire") || name_has(n, "flame") ||
           name_has(n, "smoke") || name_has(n, "cloud") || name_has(n, "Lightning") || name_has(n, "torpedo") || name_has(n, "web") ||
           name_has(n, "bubbles") || name_has(n, "Shot");
}
static bool is_boss_name(const char* n) {
    return name_has(n, "boss") || name_has(n, "queen") || name_has(n, "mantis_head") || name_has(n, "slug_head") || name_has(n, "pike_face") ||
           name_has(n, "doll_face") || name_has(n, "mutant_face") || name_has(n, "bigrobot") || name_has(n, "stag_beetle") || name_has(n, "lobster");
}

// Zustand der Hilfen
static u64 g_bee;
static float g_bx, g_by;
static bool g_beeAlive, g_beeWasAlive;
static u64 g_nextPulse, g_lastWarn, g_nextPower, g_lastEdge;
static float g_minY = 1e9f, g_maxY = -1e9f, g_minX = 1e9f, g_maxX = -1e9f;
static int g_edgeState;
static u64 g_bossAnnounced, g_bossSince;
static char g_bossName[40];
static int g_bossHp = -1;
static int g_gfxMode;
static float g_lx, g_ly, g_bw = 96, g_bh = 96;   // lokale Position (linke obere Ecke) und Groesse des Spielers
static int g_lastPowerCount = -1;
static u64 g_stageReadyAt;
static int g_lastExtra = -99;
static u64 g_assistScene;
struct HpRec { u64 p; int hp; };
static HpRec g_hp[128];
static int g_hpN;
static u64 g_lastAssist;
static int g_deaths;
static float g_lastTargetDy;
static float g_lastPdist = 1e9f;
static bool g_haveTarget;
static u64 g_targetP;

static const char* extra_name(int i) {
    static const char* const de[] = {"Tempo", "Plasma-Puls", "Bombe oder Torpedo", "Drohne", "Streuschuss", "Schild", "Blitz", "Bremse"};
    static const char* const en[] = {"Speed up", "Plasma pulse", "Bomb or torpedo", "Drone", "Spread shot", "Shield", "Lightning", "Speed down"};
    if (i < 0 || i > 7) return tr("keins", "none");
    return mod_lang() == LANG_DE ? de[i] : en[i];
}

static void apply_cheats(u64 stage) {
    u64 ch = rdq(stage + ST_CHEATS);
    if (!plausible_ptr(ch)) return;
    u8 cur[2]; if (!rd(cur, ch + CH_GODMODE, 2)) return;
    u8 want0 = S.invuln ? 1 : 0, want1 = S.noWalls ? 1 : 0;
    static u8 setByUs0, setByUs1;
    // Nur schreiben, was der Mod verwaltet; vom Trainer des Spiels gesetzte Werte nicht zuruecknehmen
    if (want0 && cur[0] != 1) { u8 v = 1; memcpy((void*)(ch + CH_GODMODE), &v, 1); setByUs0 = 1; }
    else if (!want0 && setByUs0 && cur[0]) { u8 v = 0; memcpy((void*)(ch + CH_GODMODE), &v, 1); setByUs0 = 0; }
    if (want1 && cur[1] != 1) { u8 v = 1; memcpy((void*)(ch + CH_NOBKG), &v, 1); setByUs1 = 1; }
    else if (!want1 && setByUs1 && cur[1]) { u8 v = 0; memcpy((void*)(ch + CH_NOBKG), &v, 1); setByUs1 = 0; }
}
static float g_appliedScale = 1.0f;
static void apply_speed(bool inStage) {
    u64 dir = rdq(g_exeBase + RVA_DIRECTOR);
    u64 sch = dir ? rdq(dir + DIR_SCHEDULER) : 0;
    if (!plausible_ptr(sch)) return;
    float want = inStage ? S.gameSpeed / 100.0f : 1.0f;
    float cur = rdf(sch + SCHED_TIMESCALE);
    if (cur != cur || cur <= 0 || cur > 4) return;
    if (want != g_appliedScale || (want != 1.0f && cur != want)) {
        if (cur == g_appliedScale || cur == 1.0f) {   // nicht gegen das Spiel arbeiten
            memcpy((void*)(sch + SCHED_TIMESCALE), &want, 4);
            if (want != g_appliedScale) plog("ereignisse", "Spielgeschwindigkeit %d Prozent", (int)(want * 100 + 0.5f));
            g_appliedScale = want;
        }
    }
}

static const u64 SP_NAME = 0x18;   // flcody::Sprite Name (std::string)
static bool is_powerup_name(const char* n) {
    return n[0] && (name_has(n, "flower") || name_has(n, "Flower") || name_has(n, "pollen") || name_has(n, "extra") || name_has(n, "Extra") ||
                    name_has(n, "powerup") || name_has(n, "power_up") || name_has(n, "bonus") || name_has(n, "pickup") || name_has(n, "honey"));
}
static char g_sprNames[48][40]; static int g_sprNameN;
static void note_sprite_name(const char* n, u64 off, u64 t) {
    if (!n[0] || g_sprNameN >= 48) return;
    for (int i = 0; i < g_sprNameN; i++) if (!str_cmp(g_sprNames[i], n)) return;
    fmt(g_sprNames[g_sprNameN++], 40, "%s", n);
    plog("diagnose", "Sprite-Name \"%s\" in Stage+%x%s", n, (unsigned)off, is_powerup_name(n) ? " (Extra)" : "");
}
static void gather(u64 stage, u64 t) {
    g_objs.clear();
    find_lists(stage, t);
    u64 seen[512]; int ns = 0;
    for (int li = 0; li < g_bobLists.n; li++) {
        u64 b = rdq(stage + g_bobLists[li]), e = rdq(stage + g_bobLists[li] + 8);
        if (!b || e < b || (e - b) / 8 > 1024) continue;
        int cnt = (int)((e - b) / 8);
        u64* arr = (u64*)mem_alloc(cnt * 8 + 8);
        rd_chunked(arr, b, cnt * 8);
        for (int i = 0; i < cnt; i++) {
            u64 p = arr[i];
            if (!p) continue;
            bool dup = false; for (int k = 0; k < ns; k++) if (seen[k] == p) { dup = true; break; }
            if (dup) continue;
            if (ns < 512) seen[ns++] = p;
            if (!rdb(p + BOB_ACTIVE)) continue;
            const ClassInfo* ci = class_of(p);
            if (!ci || !(ci->flags & CF_BOB)) continue;
            int hp = (int)rdd(p + BOB_HP);
            u64 node = rdq(p + BOB_NODE);
            float x, y, psx = 1, psy = 1;
            if (!node || !node_shown(node) || !world_pos(node, &x, &y, &psx, &psy)) continue;
            {   u64 wo = g_gfxMode == 2 ? BOB_W2 : BOB_W;
                x += size_ok(rdf(p + wo)) * 0.5f * psx; y -= size_ok(rdf(p + wo + 4)) * 0.5f * psy; }
            find_ki_offset(p, t);
            Obj o; memset(&o, 0, sizeof(o)); o.p = p; o.x = x; o.y = y; o.hp = hp;
            ki_name(p, o.name, sizeof(o.name));
            o.kind = is_projectile_name(o.name) ? 1 : (is_boss_name(o.name) ? 2 : 0);
            if (o.kind == 0 && hp <= 0) continue;   // Kulisse ohne Energie
            if (o.kind != 1 && hp >= HP_SOLID) o.kind = 4;
            g_objs.push(o);
        }
        mem_free(arr);
    }
    // Reine Sprites: Namen sammeln (Diagnose) und Extras am Namen erkennen
    for (int li = 0; li < g_sprLists.n; li++) {
        u64 b = rdq(stage + g_sprLists[li]), e = rdq(stage + g_sprLists[li] + 8);
        if (!b || e < b || (e - b) / 8 > 1024) continue;
        int cnt = (int)((e - b) / 8);
        for (int i = 0; i < cnt && i < 256; i++) {
            u64 p = rdq(b + (u64)i * 8);
            if (!p || !rdb(p + SP_ACTIVE)) continue;
            const ClassInfo* ci = class_of(p);
            if (!ci || !(ci->flags & CF_SPRITE) || (ci->flags & (CF_BOB | CF_BEE))) continue;
            char nm[40]; nm[0] = 0; rd_stdstring(p + SP_NAME, nm, sizeof(nm));
            note_sprite_name(nm, g_sprLists[li], t);
            if (!is_powerup_name(nm)) continue;
            u64 node = rdq(p + SP_NODE);
            float x, y, psx = 1, psy = 1;
            if (!node || !node_shown(node) || !world_pos(node, &x, &y, &psx, &psy)) continue;
            x += size_ok(rdf(p + SP_W)) * 0.5f * psx; y -= size_ok(rdf(p + SP_H)) * 0.5f * psy;
            Obj o; memset(&o, 0, sizeof(o)); o.p = p; o.x = x; o.y = y; o.kind = 3;
            fmt(o.name, sizeof(o.name), "%s", nm);
            g_objs.push(o);
        }
    }
    for (int li = 0; li < g_powerLists.n; li++) {
        u64 b = rdq(stage + g_powerLists[li]), e = rdq(stage + g_powerLists[li] + 8);
        if (!b || e < b || (e - b) / 8 > 1024) continue;
        int cnt = (int)((e - b) / 8);
        for (int i = 0; i < cnt && i < 256; i++) {
            u64 p = rdq(b + (u64)i * 8);
            const ClassInfo* ci = class_of(p);
            if (!ci || !(ci->flags & CF_POWERUP)) continue;
            if (!rdb(p + SP_ACTIVE)) continue;
            u64 node = rdq(p + SP_NODE);
            float x, y, psx = 1, psy = 1;
            if (!node || !node_shown(node) || !world_pos(node, &x, &y, &psx, &psy)) continue;
            x += size_ok(rdf(p + SP_W)) * 0.5f * psx; y -= size_ok(rdf(p + SP_H)) * 0.5f * psy;
            Obj o; memset(&o, 0, sizeof(o)); o.p = p; o.x = x; o.y = y; o.kind = 3;
            fmt(o.name, sizeof(o.name), "Powerup");
            g_objs.push(o);
        }
    }
}

static float pan_of(float dx) { return clampf(dx / 500.0f, -1, 1); }

static void hp_watch(u64 t) {
    // Treffer-Statistik fuer die Toleranz der Schusslinie
    for (int i = 0; i < g_objs.n; i++) {
        Obj& o = g_objs[i];
        if (o.kind == 3 || o.kind == 1 || o.kind == 4) continue;
        int k = -1; for (int j = 0; j < g_hpN; j++) if (g_hp[j].p == o.p) { k = j; break; }
        if (k < 0) { if (g_hpN < 128) { g_hp[g_hpN].p = o.p; g_hp[g_hpN].hp = o.hp; g_hpN++; } continue; }
        static int hitLogs;
        if (o.hp < g_hp[k].hp && hitLogs < 400) {
            hitLogs++;
            plog("kampf", "Treffer auf %s: Energie %d -> %d, dx %.0f dy %.0f", o.name[0] ? o.name : "Gegner", g_hp[k].hp, o.hp, (double)(o.x - g_bx), (double)(o.y - g_by));
        }
        g_hp[k].hp = o.hp;
    }
    if (g_hpN > 100) g_hpN = 0;
}


static Path g_xbPath; static bool g_xbFound; static u64 g_xbScene, g_xbSearchAt;
static bool xb_check(u64 q) { const ClassInfo* ci = class_of(q); return ci && (ci->flags & CF_EXTRABAR); }
static u64 g_xbHud;   // direkter Weg: Stage+0x840 -> Hud-Verwaltung -> vector<Hud*>[0]
static u64 hud_of(u64 stage) {
    u64 mgrp = rdq(stage + ST_HUDS); if (!plausible_ptr(mgrp)) return 0;
    u64 mgr = rdq(mgrp); if (!plausible_ptr(mgr)) return 0;
    u64 b = rdq(mgr), e = rdq(mgr + 8);
    if (!plausible_ptr(b) || e <= b || (e - b) > 64) return 0;
    u64 hud = rdq(b);
    return plausible_ptr(hud) ? hud : 0;
}
static u64 extrabar_view(u64 stage) {
    if (g_xbHud) {
        u64 hud = hud_of(stage);
        u64 v = hud ? rdq(hud + 0x40) : 0;
        return xb_check(v) ? v : 0;
    }
    return g_xbFound ? follow(stage, g_xbPath) : 0;
}
static void find_extrabar(u64 stage, u64 t) {
    if (g_xbScene != stage) { g_xbScene = stage; g_xbFound = false; g_xbHud = 0; g_xbSearchAt = 0; }
    if (g_xbFound || t - g_xbSearchAt < 2000) return;
    g_xbSearchAt = t;
    {   u64 hud = hud_of(stage);
        u64 v = hud ? rdq(hud + 0x40) : 0;
        if (xb_check(v)) {
            g_xbHud = hud; g_xbFound = true;
            char sn[100]; short_name(class_of(v)->name, sn, sizeof(sn));
            plog("diagnose", "Extraleiste gefunden ueber das HUD: Stage+840 -> Hud %p -> %s %p, Modell %p (Hud+38 %p)", (void*)hud, sn, (void*)v, (void*)rdq(v + 8), (void*)rdq(hud + 0x38));
            return;
        }
    }
    // Stage und Spieler durchsuchen, auch eine Ebene tief ueber Strukturen ohne Vtable
    u64 roots[2] = {stage, rdq(stage + ST_BEE)};
    for (int r = 0; r < 2 && !g_xbFound; r++) {
        u64 base = roots[r]; if (!plausible_ptr(base)) continue;
        int bytes = r == 0 ? 0x1000 : 0x900;
        u64* buf = (u64*)mem_alloc(bytes + 32); rd_chunked(buf, base, bytes);
        for (int off = 0; off < bytes && !g_xbFound; off += 8) {
            u64 q = buf[off / 8];
            if (!plausible_ptr(q) || in_image(q)) continue;
            Path p; memset(&p, 0, sizeof(p));
            int d = 0; if (r == 1) p.off[d++] = ST_BEE;
            if (xb_check(q)) { p.off[d++] = off; p.depth = d; g_xbPath = p; g_xbFound = true; break; }
            if (class_of(q)) continue;   // nur Strukturen ohne Vtable weiter verfolgen
            for (int o2 = 0; o2 < 0x100; o2 += 8) {
                u64 q2 = rdq(q + o2);
                if (plausible_ptr(q2) && !in_image(q2) && xb_check(q2)) {
                    p.off[d++] = off; p.off[d++] = o2; p.depth = d; g_xbPath = p; g_xbFound = true; break;
                }
            }
        }
        mem_free(buf);
    }
    if (g_xbFound) plog("diagnose", "Extraleiste gefunden (Suche): Pfad Tiefe %d (%x %x %x)", g_xbPath.depth, (unsigned)g_xbPath.off[0], (unsigned)g_xbPath.off[1], (unsigned)g_xbPath.off[2]);
}

static void stage_assist(u64 t) {
    bool inStage = g_sceneKind == SK_STAGE && !g_inTransition;
    apply_speed(inStage && !g_menuActive && !modmenu_open());
    if (!inStage) { g_bee = 0; return; }
    u64 stage = g_scene;
    apply_cheats(stage);
    if (t - g_lastAssist < 33) return;
    g_lastAssist = t;
    if (stage != g_assistScene) {
        g_assistScene = stage; g_stageReadyAt = t + 1500; g_bossAnnounced = 0; g_bossName[0] = 0; g_bossHp = -1; g_lastPowerCount = -1; g_edgeState = 0;
        g_minY = g_minX = 1e9f; g_maxY = g_maxX = -1e9f; g_hpN = 0; g_lastExtra = -99; g_targetP = 0;
    }
    u64 bee = rdq(stage + ST_BEE);
    const ClassInfo* bc = class_of(bee);
    if (!bc || !(bc->flags & CF_BEE)) { g_bee = 0; return; }
    g_bee = bee;
    bool alive = rdb(bee + SP_ACTIVE) != 0 && (int)rdd(bee + SP_HP) > 0;
    u64 bn = rdq(bee + SP_NODE);
    { u64 cfg = rdq(stage + ST_CHEATS); g_gfxMode = plausible_ptr(cfg) ? (int)rdd(cfg + ST_CONFIG_MODE) : 0; }
    float bpsx = 1, bpsy = 1;
    if (alive && bn && world_pos(bn, &g_bx, &g_by, &bpsx, &bpsy)) {
        float w = size_ok(rdf(bee + SP_W)), h = size_ok(rdf(bee + SP_H));
        if (w > 0) g_bw = w; if (h > 0) g_bh = h;
        g_lx = rdf(bn + N_POS_X); g_ly = rdf(bn + N_POS_Y);
        g_bx += g_bw * 0.5f * bpsx; g_by -= g_bh * 0.5f * bpsy;
        if (g_by < g_minY) g_minY = g_by; if (g_by > g_maxY) g_maxY = g_by;
        if (g_bx < g_minX) g_minX = g_bx; if (g_bx > g_maxX) g_maxX = g_bx;
    }
    // Tod
    if (g_beeWasAlive && !alive) {
        g_deaths++;
        play(SND_DEATH);
        plog("kampf", "Spieler getroffen bei %.0f/%.0f", (double)g_bx, (double)g_by);
        if (S.deathInfo) speak(tr("Getroffen", "Hit"), true);
    }
    g_beeWasAlive = alive;
    g_beeAlive = alive;
    if (!alive || g_menuActive || modmenu_open() || t < g_stageReadyAt) return;

    gather(stage, t);
    hp_watch(t);
    find_extrabar(stage, t);

    // Extraleiste (Cursor)
    if (g_xbFound) {
        u64 v = extrabar_view(g_scene);
        u64 model = v ? rdq(v + 8) : 0;
        if (model) {
            int idx = (int)rdd(model + 0x50);
            if (idx != g_lastExtra) {
                u8 mb[0x80]; rd(mb, model, sizeof(mb));
                Str h; h.init(); for (int i = 0; i < 0x80; i += 4) h.addf(" %x", *(u32*)(mb + i));
                plog("ereignisse", "Extraleiste: Auswahl %d (vorher %d). Modell:%s", idx, g_lastExtra, h.c()); h.free_();
                for (int i = 0; i < g_objs.n; i++) {
                    float dx = g_objs[i].x - g_bx, dy = g_objs[i].y - g_by;
                    if (fabsf_(dx) < 200 && fabsf_(dy) < 200)
                        plog("ereignisse", "  nahe: Art %d %s Energie %d dx %.0f dy %.0f", g_objs[i].kind, g_objs[i].name[0] ? g_objs[i].name : "?", g_objs[i].hp, (double)dx, (double)dy);
                }
            }
            if (S.extraInfo && idx != g_lastExtra && g_lastExtra != -99 && idx >= 0 && idx < 8) {
                play(SND_EXTRA);
                char b[96]; fmt(b, sizeof(b), "%s", extra_name(idx));
                speak(b, true);
            }
            g_lastExtra = idx;
        }
    }

    // Ziel: naechster Gegner vor dem Spieler
    int best = -1; float bestD = 1e9f; int bossI = -1;
    float hpSum = 0; int hpN = 0;
    for (int i = 0; i < g_objs.n; i++) if (g_objs[i].kind == 0 && g_objs[i].hp > 0) { hpSum += g_objs[i].hp; hpN++; }
    int bossHpBest = -1;
    float avgHp = hpN ? hpSum / hpN : 1;
    for (int i = 0; i < g_objs.n; i++) {
        Obj& o = g_objs[i];
        if (o.kind == 0 && o.hp >= 40 && o.hp > avgHp * 6) o.kind = 2;
        if (o.kind == 1 || o.kind == 3 || o.kind == 4) continue;
        if (o.kind == 2 && o.hp > bossHpBest) { bossHpBest = o.hp; bossI = i; }
        float dx = o.x - g_bx, dy = o.y - g_by;
        if (dx < -40) continue;
        float d = fabsf_(dx) + 2.0f * fabsf_(dy);
        if (d < bestD) { bestD = d; best = i; }
    }
    // Ziel beibehalten, solange kein anderer Gegner deutlich naeher ist (kein Springen zwischen zwei Zielen)
    if (best >= 0 && g_targetP && g_objs[best].p != g_targetP) {
        for (int i = 0; i < g_objs.n; i++) {
            Obj& o = g_objs[i];
            if (o.p != g_targetP || o.kind == 1 || o.kind == 3 || o.kind == 4) continue;
            float dx = o.x - g_bx, dy = o.y - g_by;
            if (dx < -40) break;
            if (bestD > (fabsf_(dx) + 2.0f * fabsf_(dy)) * 0.75f) best = i;
            break;
        }
    }
    g_targetP = best >= 0 ? g_objs[best].p : 0;
    g_bossHp = bossI >= 0 ? g_objs[bossI].hp : -1;
    if (bossI >= 0) {
        Obj& bo = g_objs[bossI];
        if (g_bossAnnounced != bo.p) {
            // neuer Boss: nur ansagen, wenn er anders heisst als der letzte (Bossteile wechseln sich ab)
            bool newName = str_cmp(bo.name, g_bossName) != 0 || !g_bossAnnounced;
            if (newName) {
                plog("kampf", "Boss: %s Energie %d", bo.name[0] ? bo.name : "?", bo.hp);
                if (S.bossInfo && t - g_bossSince > 4000) speak(tr("Boss", "Boss"), false);
                g_bossSince = t;
                fmt(g_bossName, sizeof(g_bossName), "%s", bo.name);
            }
            g_bossAnnounced = bo.p;
        }
    }
    g_haveTarget = best >= 0;
    if (S.echo && best >= 0 && t >= g_nextPulse) {
        Obj& o = g_objs[best];
        float dx = o.x - g_bx, dy = o.y - g_by;
        float dist = sqrtf_(dx * dx + dy * dy);
        float k = clampf(dist / 900.0f, 0, 1);
        int interval = (int)(120 + 1100 * k * k + 200 * k);
        bool onLine = fabsf_(dy) <= (float)S.lineTol;
        float vol = S.echoVol / 100.0f;
        g_lastTargetDy = dy;
        if (onLine && S.echoLine) play_ex(o.kind == 2 ? SND_BOSS : SND_ENEMY_LINE, pan_of(dx), 1.0f, vol);
        else {
            float pitch = 1.0f;
            float r = clampf(dy / 300.0f, -1, 1);
            pitch = r >= 0 ? 1.0f + r : 1.0f + r * 0.5f;    // hoeher = Gegner ueber dir
            play_ex(o.kind == 2 ? SND_BOSS : SND_ENEMY, pan_of(dx), pitch * (o.kind == 2 ? 0.6f : 1.0f), vol);
        }
        g_nextPulse = t + interval;
    }
    // Kollisionswarnung
    if (S.warn && t - g_lastWarn > 280) {
        int wi = -1; float wd = 1e9f;
        for (int i = 0; i < g_objs.n; i++) {
            Obj& o = g_objs[i];
            if (o.kind == 3) continue;
            float dx = o.x - g_bx, dy = o.y - g_by;
            float d = sqrtf_(dx * dx + dy * dy);
            if (d < 110 && d < wd) { wd = d; wi = i; }
        }
        if (wi >= 0) {
            float dy = g_objs[wi].y - g_by;
            play_ex(SND_WARN, pan_of(g_objs[wi].x - g_bx), dy > 15 ? 1.4f : (dy < -15 ? 0.7f : 1.0f), 1.0f);
            g_lastWarn = t;
        }
    }
    // Extras (Blumen)
    int pc = 0; int pi = -1; float pd = 1e9f;
    for (int i = 0; i < g_objs.n; i++) if (g_objs[i].kind == 3) {
        pc++;
        float dx = g_objs[i].x - g_bx, dy = g_objs[i].y - g_by; float d = sqrtf_(dx * dx + dy * dy);
        if (d < pd) { pd = d; pi = i; }
    }
    if (g_lastPowerCount >= 0 && pc < g_lastPowerCount && g_lastPdist < 120) play(SND_COLLECT);
    g_lastPowerCount = pc;
    g_lastPdist = pi >= 0 ? pd : 1e9f;
    if (S.powerTone && pi >= 0 && t >= g_nextPower) {
        float dx = g_objs[pi].x - g_bx, dy = g_objs[pi].y - g_by;
        float r = clampf(dy / 300.0f, -1, 1);
        play_ex(SND_POWERUP, pan_of(dx), r >= 0 ? 1.0f + r : 1.0f + r * 0.5f, 0.8f);
        g_nextPower = t + 700;
    }
    // Rand oben/unten
    // Spielflaeche 1280 x 720, Position = linke obere Ecke: x 0 .. 1280-b, y b .. 720
    if (S.edgeTone) {
        int st = 0;
        if (g_ly >= VIEW_H - 3) st |= 1; else if (g_ly <= g_bh + 3) st |= 2;
        if (g_lx <= 3) st |= 4; else if (g_lx >= VIEW_W - g_bw - 3) st |= 8;
        int fresh = st & ~g_edgeState;
        if (fresh && t - g_lastEdge > 250) {
            float pan = (fresh & 4) ? -1.0f : ((fresh & 8) ? 1.0f : 0.0f);
            float pitch = (fresh & 1) ? 1.5f : ((fresh & 2) ? 0.7f : 1.0f);
            play_ex(SND_EDGE, pan, pitch, 1.0f); g_lastEdge = t;
        }
        g_edgeState = st;
    }
}

static void stage_status(Str* o) {
    bool de = mod_lang() == LANG_DE;
    if (!g_bee) return;
    {
        float ry = (g_ly - g_bh) / (VIEW_H - g_bh), rx = g_lx / (VIEW_W - g_bw);
        const char* v = ry > 0.66f ? (de ? "oben" : "at the top") : (ry < 0.33f ? (de ? "unten" : "at the bottom") : (de ? "in der Mitte" : "in the middle"));
        const char* h = rx > 0.66f ? (de ? " rechts" : ", right") : (rx < 0.33f ? (de ? " links" : ", left") : "");
        o->addf(de ? "Du bist %s%s" : "You are %s%s", v, h);
        o->add(". ");
    }
    int en = 0, pw = 0; bool boss = false;
    for (int i = 0; i < g_objs.n; i++) { if (g_objs[i].kind == 0 || g_objs[i].kind == 2) en++; if (g_objs[i].kind == 3) pw++; if (g_objs[i].kind == 2) boss = true; }
    o->addf(de ? "%d Gegner" : "%d enemies", en);
    if (boss) { o->add(de ? ", Boss im Bild" : ", boss on screen"); if (g_bossHp > 0) o->addf(de ? ", Energie %d" : ", energy %d", g_bossHp); }
    if (pw) o->addf(de ? ", %d Extras" : ", %d power-ups", pw);
    o->add(". ");
    if (g_xbFound && g_lastExtra >= 0) o->addf(de ? "Extra-Auswahl: %s. " : "Extra selection: %s. ", extra_name(g_lastExtra));
    if (S.invuln) o->add(de ? "Unverwundbar an. " : "Invulnerable on. ");
}

// ------------------------------------------------------------ Takt
static u64 g_lastWalk;

void game_init() {
    g_nodes.init(); g_labels.init(); g_panels.init(); g_msgboxes.init(); g_stack.init();
    g_lastMenuSpeech.init();
    g_cls = (ClassInfo*)mem_alloc(sizeof(ClassInfo) * 4096);
    g_lt = (LT*)mem_alloc(sizeof(LT) * 4096);
    g_textPool = (char*)mem_alloc(TEXT_POOL);
    u64 nt = g_exeBase + rdd(g_exeBase + 0x3c);
    g_imgEnd = g_exeBase + rdd(nt + 24 + 56);   // SizeOfImage
    g_knownExe = rdd(nt + 8) == 0x6a8ef55f;
}

bool game_menu_active() { return g_menuActive; }

static u64 running_scene() {
    u64 dir = rdq(g_exeBase + RVA_DIRECTOR);
    if (!dir) return 0;
    return rdq(dir + DIR_RUNNING_SCENE);
}

void game_tick() {
    u64 t = now_ms();
    lang_update(t);
    stage_assist(t);
    if (t - g_lastWalk < 120) return;
    g_lastWalk = t;
    u64 scene = running_scene();
    const ClassInfo* ci = scene ? class_of(scene) : 0;
    if (!ci || !(ci->flags & CF_NODE)) { g_menuActive = false; return; }
    if (ci->flags & CF_TRANSITION) {
        if (!g_inTransition && S.verbose) plog("szene", "Uebergang");
        g_inTransition = true;
        return;
    }
    g_inTransition = false;
    if (scene != g_scene) {
        char sn[100]; short_name(ci->name, sn, sizeof(sn));
        int kind = scene_kind(sn);
        logf("Szene: %s", sn);
        plog("szene", "Szene %s (%p)", sn, (void*)scene);
        bool sameName = str_cmp(sn, g_sceneName) == 0;
        g_scene = scene; g_sceneKind = kind; g_sceneSince = t;
        fmt(g_sceneName, sizeof(g_sceneName), "%s", sn);
        g_mPanel = 0; g_mSel = -2; g_mTitle[0] = 0;
        g_playerFound = g_extraFound = false; g_havePrevDump = false;
        if ((S.stageAnnounce || kind != SK_STAGE) && !(sameName && kind == SK_STAGE && false)) announce_scene(sn, kind);
    }
    walk(scene);
    bool spoke = false;
    g_menuActive = g_sceneKind != SK_ATTRACT && menu_update(t, &spoke);
    texts_update(t, spoke, g_menuActive);
    stage_watch(t);
}

void game_on_shutdown() { logf("Letzte Szene: %s", g_sceneName); }

// ------------------------------------------------------------ Tasten
static void sorted_labels(Str* o, bool includeMenus) {
    Vec<Cand> c; c.init();
    for (int i = 0; i < g_labels.n; i++) {
        LRec& l = g_labels[i];
        if (!l.opaque) continue;
        if (!includeMenus && (l.item >= 0 || l.msgbox >= 0)) continue;
        Cand k; k.text = l.text; k.x = l.x; k.y = l.y; c.push(k);
    }
    for (int i = 1; i < c.n; i++) {
        Cand x = c[i]; int j = i - 1;
        while (j >= 0 && (c[j].y < x.y - 4 || (fabsf_(c[j].y - x.y) <= 4 && c[j].x > x.x))) { c[j + 1] = c[j]; j--; }
        c[j + 1] = x;
    }
    for (int i = 0; i < c.n && i < 60; i++) { if (o->n) o->add(". "); o->add(c[i].text); }
    c.free_();
}
void game_read_screen() {
    Str o; o.init();
    sorted_labels(&o, true);
    if (!o.n) o.add(tr("Kein Text auf dem Bildschirm.", "No text on screen."));
    speak_game(o.c(), true);
    o.free_();
}
void game_repeat_menu() {
    if (g_mPanel && g_lastMenuSpeech.n) speak_game(g_lastMenuSpeech.c(), true);
    else speak(tr("Kein Menue offen.", "No menu open."), true);
}
void game_status() {
    Str o; o.init();
    if (g_sceneKind == SK_STAGE) {
        sorted_labels(&o, false);
        Str s; s.init();
        stage_status(&s);
        s.add(tr("Anzeige: ", "Display: "));
        s.add(o.n ? o.c() : tr("keine Texte", "no texts"));
        speak_game(s.c(), true);
        s.free_();
    } else if (g_mPanel) game_repeat_menu();
    else { sorted_labels(&o, true); speak_game(o.n ? o.c() : tr("Kein Text auf dem Bildschirm.", "No text on screen."), true); }
    o.free_();
}
void game_keyhelp() {
    speak(tr("Tasten des Mods: F4 Tastenhilfe. F2 liest den Bildschirm. F3 wiederholt die Menueauswahl. F5 oder L3 sagt die Anzeige. "
             "F7 schneller, Umschalt F7 langsamer. F9 oder R3 wiederholt die letzte Ansage. Strg oder F10 stoppt die Sprache. "
             "F11 oder Ansicht lange halten oeffnet das Mod-Menue. F12 setzt eine Markierung im Protokoll.",
             "Mod keys: F4 help. F2 reads the screen. F3 repeats the menu selection. F5 or L3 reads the display. "
             "F7 faster, Shift F7 slower. F9 or R3 repeats the last announcement. Ctrl or F10 stops speech. "
             "F11 or holding View opens the mod menu. F12 writes a marker to the log."), true);
}

static void dump_tree() {
    plog("diagnose", "== Szenenbaum %s, %d Knoten, %d Texte, %d Menues ==", g_sceneName, g_nodes.n, g_labels.n, g_panels.n);
    int lines = 0;
    for (int i = 0; i < g_nodes.n && lines < 3000; i++) {
        NRec& n = g_nodes[i];
        if (!n.flags) continue;
        int d = 0; for (int p = n.parent; p >= 0 && d < 40; p = g_nodes[p].parent) d++;
        char sn[100]; short_name(rtti_name(n.node), sn, sizeof(sn));
        char txt[300] = "";
        if (n.flags & CF_LABEL) { rd_stdstring(n.node + LABEL_TEXT, txt, sizeof(txt)); trim(txt); }
        if (n.flags & CF_ITEMBASE) { char a[200], b[100]; rd_stdstring(n.node + MI_ID, b, sizeof(b)); rd_stdstring(n.node + MI_TEXT, a, sizeof(a)); fmt(txt, sizeof(txt), "id=%s text=%s", b, (n.flags & CF_ITEM) ? a : "-"); }
        if (n.flags & CF_PANEL) fmt(txt, sizeof(txt), "Auswahl %d", (int)rdd(n.node + MP_SELECTED));
        plog("diagnose", "%*s%s %p (%.0f/%.0f)%s %s", d * 2, "", sn, (void*)n.node, (double)n.x, (double)n.y, n.opaque ? "" : " [transparent]", txt);
        lines++;
    }
}
void game_mark(bool full) {
    static int markNo;
    markNo++;
    play(SND_MARK);
    plog("diagnose", "######## Markierung %d (Szene %s) ########", markNo, g_sceneName);
    logf("Markierung %d gesetzt.", markNo);
    if (full) dump_tree();
    if (g_sceneKind == SK_STAGE) {
        census(g_scene, full);
        dump_player(full ? "Strg+F12" : "F12");
    } else if (!full) {
        // ausserhalb des Spiels: Texte und Menues
        for (int i = 0; i < g_labels.n; i++) plog("diagnose", "Text %p (%.0f/%.0f)%s%s: %s", (void*)g_labels[i].node, (double)g_labels[i].x, (double)g_labels[i].y,
                                                   g_labels[i].item >= 0 ? " [Menueeintrag]" : "", g_labels[i].opaque ? "" : " [transparent]", g_labels[i].text);
        for (int i = 0; i < g_panels.n; i++) plog("diagnose", "Menue %p: %d Eintraege, Auswahl %d", (void*)g_panels[i].node, g_panels[i].count, g_panels[i].sel);
    }
    char b[64]; fmt(b, sizeof(b), tr("Markierung %d", "Marker %d"), markNo);
    speak(b, true);
}
