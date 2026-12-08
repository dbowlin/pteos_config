/*
 * teos_data.h — Corruption-safe binary & text models for Planets: TEOS files:
 *   - planets.dat  (2,269 bytes / 0x08DD per record)
 *   - ship.dat     (  146 bytes / 0x0092 per record)
 *   - enemies.dat  (1,309 bytes / 0x051D per record)
 *   - trader.dat   (  689 bytes / 0x02B1 per record)
 *   - game.dat     (2,020 bytes / 0x07E4 single record, 40-item table at 0x0294)
 *   - time.dat     (ASCII day integer + \r\n)
 */

#ifndef TEOS_DATA_H
#define TEOS_DATA_H

#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* ------------------------------------------------------------------------- */
/* Record Sizes & Offsets (verified from plancfg.exe & planets.exe)          */
/* ------------------------------------------------------------------------- */

#define SHIP_REC_SIZE       146     /* 0x0092 */
#define PLANET_REC_SIZE     2269    /* 0x08DD */
#define ENEMY_REC_SIZE      1309    /* 0x051D */
#define TRADER_REC_SIZE     689     /* 0x02B1 */
#define GAME_REC_SIZE       2020    /* 0x07E4 */

#define GAME_ITEM_OFFSET    0x0294
#define GAME_ITEM_STRIDE    0x22    /* 34 bytes: String[25] + int32 price + int32 max */
#define GAME_ITEM_COUNT     40

/* game.dat header (before item table) — verified from game_dump.txt & plancfg.exe */
#define GAME_HDR_I32_BASE   0x0000  /* 12 x int32 through 0x002C */
#define GAME_HDR_I32_COUNT  12
#define GAME_HDR_I32_END    0x0030  /* bytes 0x0030..0x00BF: runtime/zero; do not edit */
#define GAME_OFF_RANK_META  0x00D0  /* int32 x2 before ANSI score path; preserve */
#define GAME_OFF_SCORE_ANS  0x00D8  /* char[64] null-terminated DOS path (e.g. SCORE.ANS) */
#define GAME_OFF_SCORE_ASC  0x0114  /* String[55] ASCII score path (e.g. SCORE.ASC) */
#define GAME_OFF_BBS_NAME   0x0151  /* String[62] BBS name */
#define GAME_OFF_SYSOP_NAME 0x0193  /* String[62] sysop real name */
#define GAME_SCORE_ANS_CAP  64
#define GAME_SCORE_ASC_MAX  55
#define GAME_BBS_NAME_MAX   62
#define GAME_SYSOP_NAME_MAX 62

#define PLANET_DESC_LINES   5
#define PLANET_DESC_BASE    0x0033
#define PLANET_DESC_MAX     130
#define PLANET_DESC_STRIDE  131

#define TC_DESC_LINES       2
#define TC_DESC_BASE        0x038D
#define TC_DESC_MAX         100
#define TC_DESC_STRIDE      101

#define TRADE_RATES_BASE    0x0457

typedef struct { uint8_t raw[SHIP_REC_SIZE];   } ShipRec;
typedef struct { uint8_t raw[PLANET_REC_SIZE]; } PlanetRec;
typedef struct { uint8_t raw[ENEMY_REC_SIZE];  } EnemyRec;
typedef struct { uint8_t raw[TRADER_REC_SIZE]; } TraderRec;
typedef struct { uint8_t raw[GAME_REC_SIZE];   } GameRec;

typedef struct {
    wchar_t name[32];
    int32_t base_price;
    int32_t max_hold;
    int     is_used;
} GameItem;

static const struct {
    const wchar_t *name;
    int32_t price;
    int32_t max_hold;
} DEFAULT_ITEMS[19] = {
    { L"Shield Battery",           96,      2000000000 },
    { L"Device Of Cloaking",       5000,    0 },
    { L"AntiCloak Scanner",        100000,  0 },
    { L"Big Cargo Space",          200,     20000000 },
    { L"Medical Unit",             500,     0 },
    { L"Heating Unit",             1500,    0 },
    { L"Ice Unit",                 200,     0 },
    { L"Ground Weapon",            350,     0 },
    { L"Reactor Unit",             100000,  0 },
    { L"Novelty Pack",             100,     0 },
    { L"Tree Growth Kit",          800,     0 },
    { L"Jewel",                    2000,    0 },
    { L"Plastic Trinket",          150,     0 },
    { L"Clothes Bundle",           450,     0 },
    { L"Eden Warp Unit",           25000,   2 },
    { L"Fighter Drone",            183,     2000000000 },
    { L"Zone Atomic Bomb",         500000,  0 },
    { L"Utopia Planetary Defense", 5000000, 0 },
    { L"Onboard Printing Kit",     100000,  0 },
};

/* ------------------------------------------------------------------------- */
/* Low-Level Little-Endian & CP437 Pascal ShortString Helpers                */
/* ------------------------------------------------------------------------- */

static int16_t read_i16(const uint8_t *buf, size_t off) {
    uint16_t v = (uint16_t)buf[off] | ((uint16_t)buf[off + 1] << 8);
    return (int16_t)v;
}

static void write_i16(uint8_t *buf, size_t off, int16_t val) {
    uint16_t u = (uint16_t)val;
    buf[off]     = (uint8_t)(u & 0xFF);
    buf[off + 1] = (uint8_t)((u >> 8) & 0xFF);
}

static int32_t read_i32(const uint8_t *buf, size_t off) {
    uint32_t v = (uint32_t)buf[off]
               | ((uint32_t)buf[off + 1] << 8)
               | ((uint32_t)buf[off + 2] << 16)
               | ((uint32_t)buf[off + 3] << 24);
    return (int32_t)v;
}

static void write_i32(uint8_t *buf, size_t off, int32_t val) {
    uint32_t u = (uint32_t)val;
    buf[off]     = (uint8_t)(u & 0xFF);
    buf[off + 1] = (uint8_t)((u >> 8) & 0xFF);
    buf[off + 2] = (uint8_t)((u >> 16) & 0xFF);
    buf[off + 3] = (uint8_t)((u >> 24) & 0xFF);
}

static int read_pstr_w(const uint8_t *buf, size_t off, size_t max_len,
                       wchar_t *out, size_t out_cap) {
    uint8_t len = buf[off];
    if (len > max_len) return 0;
    if (len == 0) {
        if (out_cap > 0) out[0] = L'\0';
        return 1;
    }
    int n = MultiByteToWideChar(437, 0, (const char *)(buf + off + 1), len,
                                out, (int)(out_cap - 1));
    if (n < 0) return 0;
    out[n] = L'\0';
    return 1;
}

static int read_cstr_w(const uint8_t *buf, size_t off, size_t cap,
                       wchar_t *out, size_t out_cap) {
    size_t n = 0;
    while (n < cap && buf[off + n] != 0) {
        n++;
    }
    if (n == 0) {
        if (out_cap > 0) out[0] = L'\0';
        return 1;
    }
    int wn = MultiByteToWideChar(437, 0, (const char *)(buf + off), (int)n,
                                  out, (int)(out_cap - 1));
    if (wn < 0) return 0;
    out[wn] = L'\0';
    return 1;
}

static int write_cstr_w(uint8_t *buf, size_t off, size_t cap,
                        const wchar_t *val, const wchar_t *field_name,
                        wchar_t *err, size_t err_cap) {
    wchar_t current[260];
    if (read_cstr_w(buf, off, cap, current, 260) && wcscmp(current, val) == 0) {
        return 1;
    }
    char encoded[260];
    int wlen = (int)wcslen(val);
    int elen = 0;
    if (wlen > 0) {
        BOOL used_default = FALSE;
        elen = WideCharToMultiByte(437, WC_NO_BEST_FIT_CHARS, val, wlen,
                                   encoded, (int)sizeof(encoded), NULL, &used_default);
        if (elen <= 0 || used_default) {
            swprintf(err, err_cap, L"%s: contains a character that cannot be encoded in DOS CP437.", field_name);
            return 0;
        }
    }
    if ((size_t)elen + 1 > cap) {
        swprintf(err, err_cap, L"%s: %d bytes exceeds maximum of %u bytes (including NUL).",
                 field_name, elen, (unsigned)(cap - 1));
        return 0;
    }
    if (elen > 0) memcpy(buf + off, encoded, (size_t)elen);
    buf[off + (size_t)elen] = 0;
    if ((size_t)elen + 1 < cap) {
        memset(buf + off + 1 + (size_t)elen, 0, cap - 1 - (size_t)elen);
    }
    return 1;
}

static int write_pstr_w(uint8_t *buf, size_t off, size_t max_len,
                        const wchar_t *val, const wchar_t *field_name,
                        wchar_t *err, size_t err_cap) {
    wchar_t current[260];
    if (read_pstr_w(buf, off, max_len, current, 260) && wcscmp(current, val) == 0) {
        return 1;
    }
    char encoded[260];
    int wlen = (int)wcslen(val);
    int elen = 0;
    if (wlen > 0) {
        BOOL used_default = FALSE;
        elen = WideCharToMultiByte(437, WC_NO_BEST_FIT_CHARS, val, wlen,
                                   encoded, (int)sizeof(encoded), NULL, &used_default);
        if (elen <= 0 || used_default) {
            swprintf(err, err_cap, L"%s: contains a character that cannot be encoded in DOS CP437.", field_name);
            return 0;
        }
    }
    if ((size_t)elen > max_len) {
        swprintf(err, err_cap, L"%s: %d bytes exceeds maximum of %u bytes.",
                 field_name, elen, (unsigned)max_len);
        return 0;
    }
    buf[off] = (uint8_t)elen;
    if (elen > 0) memcpy(buf + off + 1, encoded, (size_t)elen);
    if ((size_t)elen < max_len) {
        memset(buf + off + 1 + elen, 0, max_len - (size_t)elen);
    }
    return 1;
}

static int parse_int_range(const wchar_t *text, int64_t min_v, int64_t max_v,
                           int64_t *out, const wchar_t *field_name,
                           wchar_t *err, size_t err_cap) {
    wchar_t clean[64];
    size_t j = 0;
    for (size_t i = 0; text[i] && j + 1 < 64; i++) {
        if (text[i] == L',' || text[i] == L' ' || text[i] == L'\t' || text[i] == L'$') continue;
        clean[j++] = text[i];
    }
    clean[j] = L'\0';
    if (j == 0) {
        swprintf(err, err_cap, L"%s: value cannot be empty.", field_name);
        return 0;
    }
    wchar_t *endp = NULL;
    long long v = wcstoll(clean, &endp, 10);
    if (!endp || *endp != L'\0') {
        swprintf(err, err_cap, L"%s: '%s' is not a valid integer.", field_name, text);
        return 0;
    }
    if (v < min_v || v > max_v) {
        swprintf(err, err_cap, L"%s: %lld must be between %lld and %lld.",
                 field_name, v, (long long)min_v, (long long)max_v);
        return 0;
    }
    *out = (int64_t)v;
    return 1;
}

static void strip_teos_colors(const wchar_t *src, wchar_t *dst, size_t cap) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 1 < cap; i++) {
        if (src[i] == L'`' && src[i + 1]) {
            wchar_t n = src[i + 1];
            if ((n == L'r' || n == L'R') && src[i + 2] >= L'0' && src[i + 2] <= L'7') {
                i += 2;
                continue;
            }
            if ((n >= L'0' && n <= L'9') || n == L'!' || n == L'@' || n == L'#' ||
                n == L'$' || n == L'%' || n == L'*' || n == L'b') {
                i += 1;
                continue;
            }
            if (n == L'`') {
                dst[j++] = L'`';
                i += 1;
                continue;
            }
        }
        dst[j++] = src[i];
    }
    dst[j] = L'\0';
}

static COLORREF teos_fg_color(wchar_t code, int *valid) {
    *valid = 1;
    switch (code) {
        case L'1': return RGB(0x00, 0x00, 0xAA);
        case L'2': return RGB(0x00, 0xAA, 0x00);
        case L'3': return RGB(0x00, 0xAA, 0xAA);
        case L'4': return RGB(0xAA, 0x00, 0x00);
        case L'5': return RGB(0xAA, 0x00, 0xAA);
        case L'6': return RGB(0xAA, 0x55, 0x00);
        case L'7': return RGB(0xAA, 0xAA, 0xAA);
        case L'8': return RGB(0x55, 0x55, 0x55);
        case L'9': return RGB(0x55, 0x55, 0xFF);
        case L'0': return RGB(0x55, 0xFF, 0x55);
        case L'!': return RGB(0x55, 0xFF, 0xFF);
        case L'@': return RGB(0xFF, 0x55, 0x55);
        case L'#': return RGB(0xFF, 0x55, 0xFF);
        case L'$': return RGB(0xFF, 0xFF, 0x55);
        case L'%': return RGB(0xFF, 0xFF, 0xFF);
        case L'*': return RGB(0x00, 0x00, 0x00);
        case L'b': return RGB(0xFF, 0x55, 0x55);
        default:   *valid = 0; return RGB(0xAA, 0xAA, 0xAA);
    }
}

static COLORREF teos_bg_color(wchar_t code) {
    switch (code) {
        case L'1': return RGB(0x00, 0x00, 0xAA);
        case L'2': return RGB(0x00, 0xAA, 0x00);
        case L'3': return RGB(0x00, 0xAA, 0xAA);
        case L'4': return RGB(0xAA, 0x00, 0x00);
        case L'5': return RGB(0xAA, 0x00, 0xAA);
        case L'6': return RGB(0xAA, 0x55, 0x00);
        case L'7': return RGB(0xAA, 0xAA, 0xAA);
        default:   return RGB(0x00, 0x00, 0x00);
    }
}

/* ------------------------------------------------------------------------- */
/* Record Validators                                                         */
/* ------------------------------------------------------------------------- */

static int validate_planet_rec(const PlanetRec *p) {
    wchar_t tmp[260];
    if (!read_pstr_w(p->raw, 0x0000, 50, tmp, 260)) return 0;
    for (int i = 0; i < PLANET_DESC_LINES; i++) {
        if (!read_pstr_w(p->raw, PLANET_DESC_BASE + i * PLANET_DESC_STRIDE, PLANET_DESC_MAX, tmp, 260))
            return 0;
    }
    if (!read_pstr_w(p->raw, 0x02C2, 40, tmp, 260)) return 0;
    if (!read_pstr_w(p->raw, 0x02EB, 120, tmp, 260)) return 0;
    if (!read_pstr_w(p->raw, 0x0364, 40, tmp, 260)) return 0;
    for (int i = 0; i < TC_DESC_LINES; i++) {
        if (!read_pstr_w(p->raw, TC_DESC_BASE + i * TC_DESC_STRIDE, TC_DESC_MAX, tmp, 260))
            return 0;
    }
    return 1;
}

static int validate_ship_rec(const ShipRec *s) {
    wchar_t tmp[64];
    if (!read_pstr_w(s->raw, 0x1D, 30, tmp, 64)) return 0;
    if (!read_pstr_w(s->raw, 0x3C, 8, tmp, 64)) return 0;
    if (!read_pstr_w(s->raw, 0x55, 8, tmp, 64)) return 0;
    return 1;
}

static int validate_enemy_rec(const EnemyRec *e) {
    wchar_t tmp[200];
    if (!read_pstr_w(e->raw, 0x0000, 30, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x001F, 30, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x003E, 160, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x00DF, 160, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x01D0, 160, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x0271, 160, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x0312, 160, tmp, 200)) return 0;
    if (!read_pstr_w(e->raw, 0x04D1, 30, tmp, 200)) return 0;
    return 1;
}

static int validate_trader_rec(const TraderRec *t) {
    wchar_t tmp[64];
    if (!read_pstr_w(t->raw, 0x0000, 25, tmp, 64)) return 0;
    if (!read_pstr_w(t->raw, 0x001A, 25, tmp, 64)) return 0;
    if (!read_pstr_w(t->raw, 0x0034, 25, tmp, 64)) return 0;
    if (!read_pstr_w(t->raw, 0x01D0, 30, tmp, 64)) return 0;
    if (!read_pstr_w(t->raw, 0x027C, 8, tmp, 64)) return 0;
    return 1;
}

static int validate_game_rec(const GameRec *gr) {
    wchar_t tmp[128];
    if (!read_cstr_w(gr->raw, GAME_OFF_SCORE_ANS, GAME_SCORE_ANS_CAP, tmp, 128)) return 0;
    if (!read_pstr_w(gr->raw, GAME_OFF_SCORE_ASC, GAME_SCORE_ASC_MAX, tmp, 128)) return 0;
    if (!read_pstr_w(gr->raw, GAME_OFF_BBS_NAME, GAME_BBS_NAME_MAX, tmp, 128)) return 0;
    if (!read_pstr_w(gr->raw, GAME_OFF_SYSOP_NAME, GAME_SYSOP_NAME_MAX, tmp, 128)) return 0;
    for (int i = 0; i < GAME_ITEM_COUNT; i++) {
        size_t pos = GAME_ITEM_OFFSET + (size_t)i * GAME_ITEM_STRIDE;
        if (!read_pstr_w(gr->raw, pos, 25, tmp, 64)) return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------------- */
/* File I/O, Backup & Atomic Save                                            */
/* ------------------------------------------------------------------------- */

static uint8_t *read_entire_file(const wchar_t *path, size_t *out_size) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER li;
    if (!GetFileSizeEx(h, &li) || li.QuadPart <= 0 || li.QuadPart > 64 * 1024 * 1024) {
        CloseHandle(h);
        return NULL;
    }
    size_t sz = (size_t)li.QuadPart;
    uint8_t *buf = (uint8_t *)malloc(sz);
    if (!buf) {
        CloseHandle(h);
        return NULL;
    }
    DWORD got = 0;
    if (!ReadFile(h, buf, (DWORD)sz, &got, NULL) || got != (DWORD)sz) {
        free(buf);
        CloseHandle(h);
        return NULL;
    }
    CloseHandle(h);
    *out_size = sz;
    return buf;
}

static int create_backup_file(const wchar_t *src_path, wchar_t *out_name, size_t out_cap) {
    if (GetFileAttributesW(src_path) == INVALID_FILE_ATTRIBUTES) return 0;

    wchar_t dir[MAX_PATH];
    wcsncpy(dir, src_path, MAX_PATH - 1);
    dir[MAX_PATH - 1] = L'\0';
    wchar_t *slash = wcsrchr(dir, L'\\');
    const wchar_t *fname = slash ? slash + 1 : src_path;
    if (slash) *slash = L'\0';
    else wcscpy(dir, L".");

    wchar_t bdir[MAX_PATH];
    swprintf(bdir, MAX_PATH, L"%s\\backups", dir);
    CreateDirectoryW(bdir, NULL);

    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t dest[MAX_PATH], bname[128];
    for (int n = 0; n < 100; n++) {
        if (n == 0) {
            swprintf(bname, 128, L"%s.%04d%02d%02d_%02d%02d%02d.bak",
                     fname, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        } else {
            swprintf(bname, 128, L"%s.%04d%02d%02d_%02d%02d%02d_%d.bak",
                     fname, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, n);
        }
        swprintf(dest, MAX_PATH, L"%s\\%s", bdir, bname);
        if (GetFileAttributesW(dest) == INVALID_FILE_ATTRIBUTES) break;
    }
    if (!CopyFileW(src_path, dest, FALSE)) return 0;
    if (out_name && out_cap > 0) {
        wcsncpy(out_name, bname, out_cap - 1);
        out_name[out_cap - 1] = L'\0';
    }
    return 1;
}

static int save_atomic(const wchar_t *target_path, const void *data, size_t size,
                       int make_backup, wchar_t *bak_name, size_t bak_cap,
                       wchar_t *err, size_t err_cap) {
    if (size == 0) {
        swprintf(err, err_cap, L"Refusing to write empty file.");
        return 0;
    }
    if (bak_name && bak_cap > 0) bak_name[0] = L'\0';
    if (make_backup && GetFileAttributesW(target_path) != INVALID_FILE_ATTRIBUTES) {
        create_backup_file(target_path, bak_name, bak_cap);
    }

    wchar_t tmp_path[MAX_PATH];
    swprintf(tmp_path, MAX_PATH, L"%s.tmp", target_path);

    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        swprintf(err, err_cap, L"Cannot create temporary file (error %lu).", GetLastError());
        return 0;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(h, data, (DWORD)size, &written, NULL);
    if (ok) ok = (written == (DWORD)size);
    if (ok) ok = FlushFileBuffers(h);
    CloseHandle(h);

    if (!ok) {
        DeleteFileW(tmp_path);
        swprintf(err, err_cap, L"Write failed (error %lu).", GetLastError());
        return 0;
    }
    if (!MoveFileExW(tmp_path, target_path,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path);
        swprintf(err, err_cap, L"Atomic replace failed (error %lu).", GetLastError());
        return 0;
    }
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(target_path, GetFileExInfoStandard, &fad) ||
        fad.nFileSizeLow != (DWORD)size || fad.nFileSizeHigh != 0) {
        swprintf(err, err_cap, L"Post-write verification failed: file size mismatch.");
        return 0;
    }
    return 1;
}

static void extract_game_items(const GameRec *gr, int has_game, GameItem items[GAME_ITEM_COUNT]) {
    if (has_game && gr) {
        for (int i = 0; i < GAME_ITEM_COUNT; i++) {
            size_t pos = GAME_ITEM_OFFSET + (size_t)i * GAME_ITEM_STRIDE;
            wchar_t nm[32] = L"";
            read_pstr_w(gr->raw, pos, 25, nm, 32);
            wcsncpy(items[i].name, nm, 31);
            items[i].name[31] = L'\0';
            items[i].base_price = read_i32(gr->raw, pos + 26);
            items[i].max_hold = read_i32(gr->raw, pos + 30);
            items[i].is_used = (nm[0] != L'\0');
        }
        return;
    }
    for (int i = 0; i < GAME_ITEM_COUNT; i++) {
        if (i < 19) {
            wcsncpy(items[i].name, DEFAULT_ITEMS[i].name, 31);
            items[i].name[31] = L'\0';
            items[i].base_price = DEFAULT_ITEMS[i].price;
            items[i].max_hold = DEFAULT_ITEMS[i].max_hold;
            items[i].is_used = 1;
        } else {
            items[i].name[0] = L'\0';
            items[i].base_price = 0;
            items[i].max_hold = 0;
            items[i].is_used = 0;
        }
    }
}

/* ------------------------------------------------------------------------- */
/* time.dat Helper (ASCII integer + \r\n)                                    */
/* ------------------------------------------------------------------------- */

static int load_time_dat(const wchar_t *path, int32_t *out_day) {
    size_t sz = 0;
    uint8_t *buf = read_entire_file(path, &sz);
    if (!buf) return 0;
    char tmp[32];
    size_t n = sz < 31 ? sz : 31;
    memcpy(tmp, buf, n);
    tmp[n] = '\0';
    free(buf);
    char *endp = NULL;
    long v = strtol(tmp, &endp, 10);
    if (endp == tmp) return 0;
    *out_day = (int32_t)v;
    return 1;
}

static int save_time_dat(const wchar_t *path, int32_t day,
                         wchar_t *bak, size_t bak_cap, wchar_t *err, size_t err_cap) {
    char buf[32];
    int n = sprintf(buf, "%d\r\n", (int)day);
    return save_atomic(path, buf, (size_t)n, 1, bak, bak_cap, err, err_cap);
}

/* ------------------------------------------------------------------------- */
/* Comprehensive Self-Test Mode (--selftest <dir>)                           */
/* ------------------------------------------------------------------------- */

static int run_selftest_all(const wchar_t *dir) {
    wchar_t path[MAX_PATH], err[256];
    size_t sz = 0;

    /* 1. planets.dat */
    swprintf(path, MAX_PATH, L"%s\\planets.dat", dir);
    uint8_t *pbuf = read_entire_file(path, &sz);
    if (!pbuf || sz % PLANET_REC_SIZE != 0) { free(pbuf); return 1; }
    int pcnt = (int)(sz / PLANET_REC_SIZE);
    for (int i = 0; i < pcnt; i++) {
        if (!validate_planet_rec((const PlanetRec *)(pbuf + (size_t)i * PLANET_REC_SIZE))) { free(pbuf); return 2; }
    }
    free(pbuf);

    /* 2. ship.dat */
    swprintf(path, MAX_PATH, L"%s\\ship.dat", dir);
    uint8_t *sbuf = read_entire_file(path, &sz);
    if (!sbuf || sz % SHIP_REC_SIZE != 0) { free(sbuf); return 3; }
    int scnt = (int)(sz / SHIP_REC_SIZE);
    for (int i = 0; i < scnt; i++) {
        if (!validate_ship_rec((const ShipRec *)(sbuf + (size_t)i * SHIP_REC_SIZE))) { free(sbuf); return 4; }
    }
    /* Patch isolation + CP437 rejection */
    ShipRec scopy;
    memcpy(scopy.raw, sbuf, SHIP_REC_SIZE);
    write_i16(scopy.raw, 0x00, 65);
    write_i16(scopy.raw, 0x0B, 1);
    write_i32(scopy.raw, 0x51, 75000);
    for (int i = 0; i < SHIP_REC_SIZE; i++) {
        int ok_off = (i == 0x00 || i == 0x01 || i == 0x0B || i == 0x0C || (i >= 0x51 && i <= 0x54));
        if (!ok_off && scopy.raw[i] != sbuf[i]) { free(sbuf); return 5; }
    }
    if (write_pstr_w(scopy.raw, 0x1D, 30, L"Bad \x2603", L"Model", err, 256)) { free(sbuf); return 6; }
    if (!write_pstr_w(scopy.raw, 0x1D, 30, L"`b\x00AB`4Test\x00BB", L"Model", err, 256)) { free(sbuf); return 7; }
    free(sbuf);

    /* 3. enemies.dat */
    swprintf(path, MAX_PATH, L"%s\\enemies.dat", dir);
    uint8_t *ebuf = read_entire_file(path, &sz);
    if (!ebuf || sz % ENEMY_REC_SIZE != 0) { free(ebuf); return 8; }
    int ecnt = (int)(sz / ENEMY_REC_SIZE);
    for (int i = 0; i < ecnt; i++) {
        if (!validate_enemy_rec((const EnemyRec *)(ebuf + (size_t)i * ENEMY_REC_SIZE))) { free(ebuf); return 9; }
    }
    /* Patch isolation + CP437 on first NPC record */
    {
        EnemyRec ecopy;
        memcpy(ecopy.raw, ebuf, ENEMY_REC_SIZE);
        write_i32(ecopy.raw, 0x03B3, 12345);
        ecopy.raw[0x03C3] = 1;
        write_i16(ecopy.raw, 0x04CF, 42);
        for (int i = 0; i < ENEMY_REC_SIZE; i++) {
            int ok = (i >= 0x03B3 && i <= 0x03B6) || i == 0x03C3 ||
                     (i >= 0x04CF && i <= 0x04D0);
            if (!ok && ecopy.raw[i] != ebuf[i]) { free(ebuf); return 14; }
        }
        if (write_pstr_w(ecopy.raw, 0x0000, 30, L"Bad \x2603", L"NPC Name", err, 256)) { free(ebuf); return 15; }
        if (!write_pstr_w(ecopy.raw, 0x003E, 160, L"`bTest`4", L"Boast", err, 256)) { free(ebuf); return 16; }
    }
    /* Round-trip save (no backup) of full enemies.dat */
    {
        wchar_t tmp[MAX_PATH], err2[256];
        GetTempPathW(MAX_PATH, tmp);
        wcscat(tmp, L"teos_selftest_enemies.dat");
        if (!save_atomic(tmp, ebuf, sz, 0, NULL, 0, err2, 256)) { free(ebuf); return 17; }
        size_t sz2 = 0;
        uint8_t *ebuf2 = read_entire_file(tmp, &sz2);
        DeleteFileW(tmp);
        if (!ebuf2 || sz2 != sz || memcmp(ebuf2, ebuf, sz) != 0) { free(ebuf2); free(ebuf); return 17; }
        free(ebuf2);
    }
    free(ebuf);

    /* 4. trader.dat */
    swprintf(path, MAX_PATH, L"%s\\trader.dat", dir);
    uint8_t *tbuf = read_entire_file(path, &sz);
    if (!tbuf || sz % TRADER_REC_SIZE != 0) { free(tbuf); return 10; }
    int tcnt = (int)(sz / TRADER_REC_SIZE);
    for (int i = 0; i < tcnt; i++) {
        if (!validate_trader_rec((const TraderRec *)(tbuf + (size_t)i * TRADER_REC_SIZE))) { free(tbuf); return 11; }
    }
    free(tbuf);

    /* 5. game.dat */
    swprintf(path, MAX_PATH, L"%s\\game.dat", dir);
    uint8_t *gbuf = read_entire_file(path, &sz);
    if (!gbuf || sz != GAME_REC_SIZE) { free(gbuf); return 12; }
    if (!validate_game_rec((const GameRec *)gbuf)) { free(gbuf); return 13; }
    /* Item-table patch isolation: header bytes before 0x0294 stay verbatim */
    {
        GameRec gcopy;
        memcpy(gcopy.raw, gbuf, GAME_REC_SIZE);
        size_t pos = GAME_ITEM_OFFSET;
        write_i32(gcopy.raw, pos + 26, 999);
        write_i32(gcopy.raw, pos + 30, 5);
        if (!write_pstr_w(gcopy.raw, pos, 25, L"SelfTest Item", L"Item Name", err, 256)) { free(gbuf); return 18; }
        for (size_t i = 0; i < GAME_ITEM_OFFSET; i++) {
            if (gcopy.raw[i] != gbuf[i]) { free(gbuf); return 18; }
        }
        for (int slot = 1; slot < GAME_ITEM_COUNT; slot++) {
            size_t p = GAME_ITEM_OFFSET + (size_t)slot * GAME_ITEM_STRIDE;
            for (size_t j = 0; j < GAME_ITEM_STRIDE; j++) {
                if (gcopy.raw[p + j] != gbuf[p + j]) { free(gbuf); return 18; }
            }
        }
    }
    {
        wchar_t tmp[MAX_PATH], err2[256];
        GetTempPathW(MAX_PATH, tmp);
        wcscat(tmp, L"teos_selftest_game.dat");
        if (!save_atomic(tmp, gbuf, GAME_REC_SIZE, 0, NULL, 0, err2, 256)) { free(gbuf); return 19; }
        size_t sz2 = 0;
        uint8_t *gbuf2 = read_entire_file(tmp, &sz2);
        DeleteFileW(tmp);
        if (!gbuf2 || sz2 != GAME_REC_SIZE || memcmp(gbuf2, gbuf, GAME_REC_SIZE) != 0) {
            free(gbuf2); free(gbuf); return 19;
        }
        free(gbuf2);
    }
    free(gbuf);

    /* 6. time.dat */
    swprintf(path, MAX_PATH, L"%s\\time.dat", dir);
    int32_t day = -1;
    if (!load_time_dat(path, &day) || day < 0) return 20;

    return 0;
}

#endif /* TEOS_DATA_H */
