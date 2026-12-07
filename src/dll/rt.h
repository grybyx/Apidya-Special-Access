// Kleine Laufzeitbibliothek: Speicher, Strings, Formatierung, Vektoren.
#pragma once
#include "win.h"
#include <stdarg.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t i32;
typedef int64_t i64;

extern "C" void* memset(void* d, int c, size_t n);
extern "C" void* memcpy(void* d, const void* s, size_t n);
extern "C" void* memmove(void* d, const void* s, size_t n);
extern "C" int memcmp(const void* a, const void* b, size_t n);
extern "C" size_t strlen(const char* s);

void* mem_alloc(size_t n);
void* mem_realloc(void* p, size_t n);
void mem_free(void* p);

inline void* operator new(size_t, void* p) noexcept { return p; }

int str_cmp(const char* a, const char* b);
int str_icmp(const char* a, const char* b);
bool str_starts(const char* s, const char* pre);
bool str_ends(const char* s, const char* suf);
const char* str_find(const char* s, const char* sub);
size_t wlen(const WCHAR* s);
void wcopy(WCHAR* d, const WCHAR* s, size_t cap);
void wcat(WCHAR* d, const WCHAR* s, size_t cap);
int str_to_int(const char* s, int def);
bool is_digit(char c);

// Formatierung: %d %u %x %X %llx %llu %lld %s %c %f (eine Nachkommastelle) %.2f %p %%
int fmt_v(char* buf, int cap, const char* f, va_list ap);
int fmt(char* buf, int cap, const char* f, ...);

// Dynamischer UTF-8-String
struct Str {
    char* p; int n; int cap;
    void init() { p = 0; n = 0; cap = 0; }
    void free_() { if (p) mem_free(p); p = 0; n = cap = 0; }
    void reserve(int c);
    void clear() { n = 0; if (p) p[0] = 0; }
    void set(const char* s) { clear(); add(s); }
    void setn(const char* s, int len) { clear(); addn(s, len); }
    void add(const char* s) { if (s) addn(s, (int)strlen(s)); }
    void addn(const char* s, int len);
    void addc(char c) { addn(&c, 1); }
    void addf(const char* f, ...);
    const char* c() const { return p ? p : ""; }
    bool eq(const char* s) const { return str_cmp(c(), s ? s : "") == 0; }
    bool empty() const { return n == 0; }
};

template <class T> struct Vec {
    T* d; int n; int cap;
    void init() { d = 0; n = 0; cap = 0; }
    void free_() { if (d) mem_free(d); d = 0; n = cap = 0; }
    void clear() { n = 0; }
    void reserve(int c) {
        if (c <= cap) return;
        int nc = cap ? cap * 2 : 16; while (nc < c) nc *= 2;
        d = (T*)mem_realloc(d, sizeof(T) * nc); cap = nc;
    }
    T& push(const T& v) { reserve(n + 1); memcpy(&d[n], &v, sizeof(T)); return d[n++]; }
    T& operator[](int i) { return d[i]; }
    const T& operator[](int i) const { return d[i]; }
    void remove(int i) { if (i < 0 || i >= n) return; memmove(&d[i], &d[i + 1], sizeof(T) * (n - i - 1)); n--; }
};

// UTF-8 <-> UTF-16 (Ergebnis im Heap; mit mem_free freigeben)
WCHAR* utf8_to_w(const char* s);
char* w_to_utf8(const WCHAR* s);

// Zeit
u64 now_ms();

// Base64
void base64_enc(const u8* src, int n, Str* out);

// Kleinschreibung (ASCII + deutsche Umlaute in UTF-8 werden belassen)
void str_lower_ascii(char* s);

inline float fabsf_(float x) { return x < 0 ? -x : x; }
inline int iabs(int x) { return x < 0 ? -x : x; }
inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
inline float sqrtf_(float x) { return __builtin_sqrtf(x); }
