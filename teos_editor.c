/*
 * teos_editor.c — Pure C standalone Win32 GUI editor for Planets: TEOS.
 *
 * Edits:
 *   1. Planets  (planets.dat)
 *   2. Ships    (ship.dat)
 *   3. NPCs     (enemies.dat)
 *   4. Players  (trader.dat)
 *   5. Items    (game.dat — 40-item table at 0x0294)
 *   6. Time     (time.dat — current game day)
 *
 * Compile with Visual Studio Community (vcvars64.bat):
 *   cl /nologo /O2 /W4 /WX /MT /DUNICODE /D_UNICODE teos_editor.c ^
 *      /link user32.lib gdi32.lib comctl32.lib shell32.lib ole32.lib ^
 *          dwmapi.lib uxtheme.lib ^
 *      /utf-8 /SUBSYSTEM:WINDOWS /OUT:teos_editor.exe
 */

#include "teos_data.h"
#include "teos_theme.h"
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>

#define TEOS_TOOLBAR_H 78
#define TEOS_NAV_W 252
#define TEOS_INDEX_W 242
static int g_index_w = TEOS_INDEX_W;

static int teos_index_span(int pane_w) {
    int w = g_index_w;
    int maxw = pane_w - 460;
    if (maxw < 220) maxw = 220;
    if (w < 200) w = 200;
    if (w > 640) w = 640;
    if (w > maxw) w = maxw;
    return w;
}
#define TEOS_COLOR_BAR_H 62
#define ID_NAV_BASE 1090
#define CBAR_FG0 1
#define CBAR_BG0 20

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

/* ------------------------------------------------------------------------- */
/* Control IDs                                                               */
/* ------------------------------------------------------------------------- */

enum {
    ID_BTN_OPEN = 1001,
    ID_BTN_RELOAD,
    ID_BTN_SAVE_CUR,
    ID_BTN_SAVE_ALL,
    ID_BTN_BACKUP,
    ID_BTN_COLOR_EDIT,
    ID_BTN_PATCH_DOS,
    ID_BTN_THEME,
    ID_CHK_USNUM,
    ID_MAIN_TAB,
    ID_STATUS,

    /* Tab 0: Planets */
    ID_P_LIST = 2001, ID_P_ADD, ID_P_SET_NONHQ_INDEP, ID_P_APPLY, ID_P_REVERT, ID_P_SUBTAB,
    ID_PSUB_BTN0 = 2300, ID_PSUB_BTN1, ID_PSUB_BTN2,
    ID_P_NAME, ID_P_TC_NAME, ID_P_TRADER_NAME, ID_P_GENDER_M, ID_P_GENDER_F, ID_P_TRADER_LOOKS,
    ID_P_DESC_0, ID_P_DESC_1, ID_P_DESC_2, ID_P_DESC_3, ID_P_DESC_4,
    ID_P_TCDESC_0, ID_P_TCDESC_1, ID_P_PREVIEW,
    ID_P_CHK_BANK = 2100, ID_P_CHK_ALLY, ID_P_CHK_MARAK, ID_P_CHK_DREAM,
    ID_P_CHK_GOSSIP, ID_P_CHK_NOEDEN, ID_P_CHK_UTOPIA, ID_P_CHK_DEL,
    ID_P_OWN_ALLY, ID_P_OWN_MARAK, ID_P_OWN_INDEP, ID_P_OWN_PLAYER, ID_P_OWN_NUM,
    ID_P_POP, ID_P_ARMY, ID_P_GFX, ID_P_INCOME, ID_P_TRADES, ID_P_UPWR, ID_P_UFIRE,
    ID_P_RATES_LV = 2200, ID_P_RATES_SHOWALL, ID_P_RATES_EDIT, ID_P_RATES_SET, ID_P_RATES_ALL100, ID_P_RATES_ALL0,

    /* Tab 1: Ships */
    ID_S_LIST = 3001, ID_S_ADD, ID_S_UP, ID_S_DOWN, ID_S_APPLY, ID_S_REVERT,
    ID_S_MODEL, ID_S_LOOKS, ID_S_ANSI, ID_S_AVAIL, ID_S_PREVIEW,
    ID_S_PRICE, ID_S_ODDS, ID_S_REACTORS, ID_S_JUMPS, ID_S_MAX_F, ID_S_START_F,
    ID_S_MAX_S, ID_S_START_S, ID_S_TORPS, ID_S_MAX_CARGO, ID_S_BUY_CARGO,
    ID_S_ALL_NORMAL, ID_S_ALL_ALLY, ID_S_ALL_MARAK,
    ID_S_GLYPH_BASE = 3100,

    /* Tab 2: NPCs (enemies.dat) */
    ID_E_LIST = 4001, ID_E_ADD, ID_E_APPLY, ID_E_REVERT, ID_E_SUBTAB,
    ID_ESUB_BTN0 = 4300, ID_ESUB_BTN1,
    ID_E_NAME, ID_E_SHIPNAME, ID_E_MODEL, ID_E_ORG, ID_E_GENDER_M, ID_E_GENDER_F, ID_E_BLOWN,
    ID_E_EXP, ID_E_BUCKS, ID_E_FIGHT, ID_E_MAX_F, ID_E_SHIELD, ID_E_MAX_S,
    ID_E_HOLDS, ID_E_REACT, ID_E_TORPS, ID_E_JUMPS, ID_E_ODDS, ID_E_INTEL, ID_E_ATT, ID_E_GIFT,
    ID_E_TXT_0, ID_E_TXT_1, ID_E_TXT_2, ID_E_TXT_3, ID_E_TXT_4, ID_E_PREVIEW,

    /* Tab 3: Players (trader.dat) */
    ID_T_LIST = 5001, ID_T_APPLY, ID_T_REVERT, ID_T_SUBTAB,
    ID_TSUB_BTN0 = 5300, ID_TSUB_BTN1,
    ID_T_NAME, ID_T_REALNAME, ID_T_ORG, ID_T_GENDER_M, ID_T_GENDER_F,
    ID_T_CLOAK, ID_T_BLOWN, ID_T_DELETED,
    ID_T_PLANET, ID_T_EXP, ID_T_BUCKS, ID_T_BANK, ID_T_HYPER,
    ID_T_FIGHT, ID_T_SHIELD, ID_T_AKILLS, ID_T_MKILLS, ID_T_NKILLS,
    ID_T_SHIPNAME, ID_T_MODEL, ID_T_SYM, ID_T_ODDS,
    ID_T_MAX_F, ID_T_MAX_S, ID_T_MAX_H, ID_T_MAX_R, ID_T_MAX_T, ID_T_JUMPS,
    ID_T_CARGO_LV, ID_T_CARGO_QTY, ID_T_CARGO_SET,

    /* Tab 4: Items (game.dat) */
    ID_ISUB_BTN0 = 6300, ID_ISUB_BTN1,
    ID_I_SUBTAB = 6000,
    ID_I_LV = 6001, ID_I_NAME, ID_I_PRICE, ID_I_MAX, ID_I_UPDATE, ID_I_CLEAR,
    ID_G_CFG_BASE = 6100, /* 6100..6111 = 12 int32 header fields */
    ID_G_STR_ANS = 6120, ID_G_STR_ASC, ID_G_STR_BBS, ID_G_STR_SYSOP,
    ID_G_CFG_APPLY = 6124,

    /* Tab 5: Time (time.dat) */
    ID_TM_DAY = 7001, ID_TM_SAVE,

    /* Color Editor Modal Dialog */
    ID_CD_EDIT = 8001,
    ID_CD_COUNTER,
    ID_CD_PREVIEW,
    ID_CD_STRIP,
    ID_CD_OK,
    ID_CD_CANCEL,
    ID_CD_FG_BASE = 8100,
    ID_CD_BG_BASE = 8200,
    ID_CD_SYM_BASE = 8300,
};

static const wchar_t *GLYPHS[] = {
    L"\x00AB", L"\x00BB", L"\x2261", L"\x25A0", L"\x2580", L"\x2584", L"\x2588", L"\x2500"
};
#define GLYPH_COUNT 8

/* ------------------------------------------------------------------------- */
/* Global Application State                                                  */
/* ------------------------------------------------------------------------- */

typedef struct {
    HWND hwnd;
    HFONT font_ui, font_mono, font_bold, font_caption, font_subtitle, font_display, font_section;
    int suppress_notify;

    wchar_t data_dir[MAX_PATH];
    wchar_t planets_path[MAX_PATH], ships_path[MAX_PATH], enemies_path[MAX_PATH];
    wchar_t traders_path[MAX_PATH], game_path[MAX_PATH], time_path[MAX_PATH];

    int has_planets, has_ships, has_enemies, has_traders, has_game, has_time;

    PlanetRec *planets; int planet_count, planet_cap, sel_planet, planets_dirty;
    ShipRec   *ships;   int ship_count,   ship_cap,   sel_ship,   ships_dirty;
    EnemyRec  *enemies; int enemy_count,  enemy_cap,  sel_enemy,  enemies_dirty;
    TraderRec *traders; int trader_count, trader_cap, sel_trader, traders_dirty;

    GameRec game;       int game_dirty, sel_item, game_subtab;
    GameItem items[GAME_ITEM_COUNT];

    int32_t game_day;   int time_dirty;

    int rate_row_to_item[GAME_ITEM_COUNT], rate_row_count, sel_rate_item;
    int sel_cargo_item;

    /* Chrome / toolbar */
    HWND hToolbar, hNav, hNavBtn[6], hAppTitle, hAppSubtitle, hDirCaption, hDirLabel, hMainTab, hStatus;
    HWND hPanes[6];

    /* Tab 0: Planets */
    HWND hPSidebar, hPSideLbl;
    HWND hPSubTab, hPSubGen, hPSubAttr, hPSubRates, hPGenBody;
    HWND hPColorBar;
    HWND hPIndepTitle, hPIndepHint;
    HWND hPList, hPHeader, hPPreview;
    HWND hPName, hPTcName, hPTraderName, hPGenderM, hPGenderF, hPTraderLooks;
    HWND hPDesc[5], hPTcDesc[2], hPChk[8];
    HWND hPOwnAlly, hPOwnMarak, hPOwnIndep, hPOwnPlayer, hPOwnNum;
    HWND hPPop, hPArmy, hPGfx, hPIncome, hPTrades, hPUPwr, hPUFire;
    HWND hPRatesLV, hPRatesShowAll, hPRatesEdit, hPRatesItemLbl;

    /* Tab 1: Ships */
    HWND hSSidebar, hSSideLbl, hSForm, hSBulkBox, hSBulkHint;
    HWND hSColorBar;
    HWND hSList, hSHeader, hSPreview;
    HWND hSModel, hSLooks, hSAnsi, hSAvail;
    HWND hSPrice, hSOdds, hSReactors, hSJumps, hSMaxF, hSStartF;
    HWND hSMaxS, hSStartS, hSTorps, hSMaxCargo, hSBuyCargo;

    /* Tab 2: NPCs */
    HWND hESubTab, hESubStats, hESubText, hETextBody;
    HWND hESidebar, hESideLbl;
    HWND hEBanner, hEList, hEHeader, hEPreview, hEColorBar;
    HWND hEName, hEShipName, hEModel, hEOrg, hEGenderM, hEGenderF, hEBlown;
    HWND hEExp, hEBucks, hEFight, hEMaxF, hEShield, hEMaxS;
    HWND hEHolds, hEReact, hETorps, hEJumps, hEOdds, hEIntel, hEAtt, hEGift;
    HWND hETxt[5];

    /* Tab 3: Players */
    HWND hTSubTab, hTSubProf, hTSubShip;
    HWND hTSidebar, hTSideLbl;
    HWND hTList, hTHeader;
    HWND hTName, hTRealName, hTOrg, hTGenderM, hTGenderF, hTCloak, hTBlown, hTDel;
    HWND hTPlanet, hTExp, hTBucks, hTBank, hTHyper, hTFight, hTShield, hTAKills, hTMKills, hTNKills;
    HWND hTShipName, hTModel, hTSym, hTOdds, hTMaxF, hTMaxS, hTMaxH, hTMaxR, hTMaxT, hTJumps;
    HWND hTCargoLV, hTCargoLbl, hTCargoQty;

    /* Tab 4: Items / Game Config (game.dat) */
    HWND hISubTab, hISubItems, hISubConfig;
    HWND hILV, hILbl, hIName, hIPrice, hIMax;
    HWND hGCfgNum[GAME_HDR_I32_COUNT];
    HWND hGCfgAnsi, hGCfgAscii, hGCfgBbs, hGCfgSysop;

    /* Tab 5: Time */
    HWND hTmDay, hTmInfo;

    /* Last focused color-capable EDIT control */
    HWND hLastColorEdit;
    int  lastColorMax;
    wchar_t lastColorLabel[64];
} AppState;

static AppState g;
static int g_chrome_split;
static int g_nav_footer;
static int g_us_numbers;

/* ------------------------------------------------------------------------- */
/* Forward Declarations                                                      */
/* ------------------------------------------------------------------------- */

static void set_status(const wchar_t *msg);
static void update_tab_titles(void);
static void open_color_editor(HWND target_edit, int max_bytes, const wchar_t *label);
static void action_patch_dos_exes(void);
static void refresh_planet_list(void);  static void load_planet_form(int idx);  static int commit_planet_form(int show_ok);
static void refresh_rates_lv(void);
static void refresh_ship_list(void);    static void load_ship_form(int idx);    static int commit_ship_form(int show_ok);
static void refresh_enemy_list(void);   static void load_enemy_form(int idx);   static int commit_enemy_form(int show_ok);
static void refresh_trader_list(void);  static void load_trader_form(int idx);  static int commit_trader_form(int show_ok);
static void refresh_trader_cargo_lv(void);
static void refresh_items_lv(void);     static void load_item_form(int idx);
static void load_game_config_form(void); static int commit_game_config_form(int show_ok);
static void load_directory(const wchar_t *dir);
static void layout_chrome(HWND hwnd);
static void layout_tab_contents(void);
static void teos_insert_color_code(const wchar_t *code);
static HWND teos_create_color_bar(HWND parent);
static void teos_layout_color_bar(HWND bar);

static void teos_num_text(wchar_t *out, size_t cap, long long v, int money) {
    if (!out || cap < 2) return;
    if (!g_us_numbers) {
        swprintf(out, cap, L"%lld", v);
        return;
    }
    int neg = v < 0;
    unsigned long long mag = neg ? (unsigned long long)(-(v + 1)) + 1ULL : (unsigned long long)v;
    wchar_t digits[32];
    swprintf(digits, 32, L"%llu", mag);
    NUMBERFMTW nf;
    nf.NumDigits = 0;
    nf.LeadingZero = 0;
    nf.Grouping = 3;
    nf.lpDecimalSep = L".";
    nf.lpThousandSep = L",";
    nf.NegativeOrder = 1;
    wchar_t grouped[40];
    if (!GetNumberFormatW(LOCALE_INVARIANT, 0, digits, &nf, grouped, 40))
        wcscpy(grouped, digits);
    if (money && neg) swprintf(out, cap, L"-$%s", grouped);
    else if (money) swprintf(out, cap, L"$%s", grouped);
    else if (neg) swprintf(out, cap, L"-%s", grouped);
    else { wcsncpy(out, grouped, cap - 1); out[cap - 1] = L'\0'; }
}

static void teos_put_num(HWND h, long long v, int money) {
    wchar_t buf[48];
    teos_num_text(buf, 48, v, money);
    SetWindowTextW(h, buf);
}

static void teos_limit(HWND ed, int n) {
    if (ed && n > 0) SendMessageW(ed, EM_SETLIMITTEXT, (WPARAM)n, 0);
}

static void teos_reformat_edit(HWND h, int money) {
    if (!h) return;
    wchar_t cur[64], err[32];
    GetWindowTextW(h, cur, 64);
    int64_t v = 0;
    if (!parse_int_range(cur, -9223372036854775807LL, 9223372036854775807LL, &v, L"value", err, 32))
        return;
    wchar_t next[48];
    teos_num_text(next, 48, v, money);
    if (wcscmp(cur, next) != 0) SetWindowTextW(h, next);
}

static void teos_refresh_numbers(void) {
    int prev = g.suppress_notify;
    g.suppress_notify = 1;
    teos_reformat_edit(g.hPOwnNum, 0);
    teos_reformat_edit(g.hPPop, 0);
    teos_reformat_edit(g.hPArmy, 0);
    teos_reformat_edit(g.hPGfx, 0);
    teos_reformat_edit(g.hPIncome, 1);
    teos_reformat_edit(g.hPTrades, 0);
    teos_reformat_edit(g.hPUPwr, 0);
    teos_reformat_edit(g.hPUFire, 0);
    teos_reformat_edit(g.hPRatesEdit, 0);
    teos_reformat_edit(g.hSPrice, 1);
    teos_reformat_edit(g.hSOdds, 0);
    teos_reformat_edit(g.hSReactors, 0);
    teos_reformat_edit(g.hSJumps, 0);
    teos_reformat_edit(g.hSMaxF, 0);
    teos_reformat_edit(g.hSStartF, 0);
    teos_reformat_edit(g.hSMaxS, 0);
    teos_reformat_edit(g.hSStartS, 0);
    teos_reformat_edit(g.hSTorps, 0);
    teos_reformat_edit(g.hSMaxCargo, 0);
    teos_reformat_edit(g.hSBuyCargo, 0);
    teos_reformat_edit(g.hEExp, 0);
    teos_reformat_edit(g.hEBucks, 1);
    teos_reformat_edit(g.hEFight, 0);
    teos_reformat_edit(g.hEMaxF, 0);
    teos_reformat_edit(g.hEShield, 0);
    teos_reformat_edit(g.hEMaxS, 0);
    teos_reformat_edit(g.hEHolds, 0);
    teos_reformat_edit(g.hEReact, 0);
    teos_reformat_edit(g.hETorps, 0);
    teos_reformat_edit(g.hEJumps, 0);
    teos_reformat_edit(g.hEOdds, 0);
    teos_reformat_edit(g.hEIntel, 0);
    teos_reformat_edit(g.hEAtt, 0);
    teos_reformat_edit(g.hEGift, 0);
    teos_reformat_edit(g.hTPlanet, 0);
    teos_reformat_edit(g.hTExp, 0);
    teos_reformat_edit(g.hTBucks, 1);
    teos_reformat_edit(g.hTBank, 1);
    teos_reformat_edit(g.hTHyper, 0);
    teos_reformat_edit(g.hTFight, 0);
    teos_reformat_edit(g.hTShield, 0);
    teos_reformat_edit(g.hTAKills, 0);
    teos_reformat_edit(g.hTMKills, 0);
    teos_reformat_edit(g.hTNKills, 0);
    teos_reformat_edit(g.hTOdds, 0);
    teos_reformat_edit(g.hTMaxF, 0);
    teos_reformat_edit(g.hTMaxS, 0);
    teos_reformat_edit(g.hTMaxH, 0);
    teos_reformat_edit(g.hTMaxR, 0);
    teos_reformat_edit(g.hTMaxT, 0);
    teos_reformat_edit(g.hTJumps, 0);
    teos_reformat_edit(g.hTCargoQty, 0);
    teos_reformat_edit(g.hIPrice, 1);
    teos_reformat_edit(g.hIMax, 0);
    for (int i = 0; i < GAME_HDR_I32_COUNT; i++) teos_reformat_edit(g.hGCfgNum[i], i == 10);
    teos_reformat_edit(g.hTmDay, 0);
    if (g.hPRatesLV) refresh_rates_lv();
    if (g.hILV) refresh_items_lv();
    if (g.hTCargoLV && g.sel_trader >= 0) refresh_trader_cargo_lv();
    g.suppress_notify = prev;
}

static void teos_apply_text_limits(void) {
    teos_limit(g.hPName, 50);
    teos_limit(g.hPTcName, 40);
    teos_limit(g.hPTraderName, 40);
    teos_limit(g.hPTraderLooks, 120);
    for (int i = 0; i < 5; i++) teos_limit(g.hPDesc[i], 130);
    for (int i = 0; i < 2; i++) teos_limit(g.hPTcDesc[i], 100);
    teos_limit(g.hSModel, 30);
    teos_limit(g.hSLooks, 8);
    teos_limit(g.hSAnsi, 8);
    teos_limit(g.hEName, 30);
    teos_limit(g.hEShipName, 30);
    teos_limit(g.hEModel, 30);
    for (int i = 0; i < 5; i++) teos_limit(g.hETxt[i], 160);
    teos_limit(g.hTName, 25);
    teos_limit(g.hTRealName, 25);
    teos_limit(g.hTShipName, 25);
    teos_limit(g.hTModel, 30);
    teos_limit(g.hTSym, 8);
    teos_limit(g.hIName, 25);
    teos_limit(g.hGCfgAnsi, 63);
    teos_limit(g.hGCfgAscii, GAME_SCORE_ASC_MAX);
    teos_limit(g.hGCfgBbs, GAME_BBS_NAME_MAX);
    teos_limit(g.hGCfgSysop, GAME_SYSOP_NAME_MAX);
    HWND nums[] = {
        g.hPOwnNum, g.hPPop, g.hPArmy, g.hPGfx, g.hPIncome, g.hPTrades, g.hPUPwr, g.hPUFire, g.hPRatesEdit,
        g.hSPrice, g.hSOdds, g.hSReactors, g.hSJumps, g.hSMaxF, g.hSStartF, g.hSMaxS, g.hSStartS,
        g.hSTorps, g.hSMaxCargo, g.hSBuyCargo,
        g.hEExp, g.hEBucks, g.hEFight, g.hEMaxF, g.hEShield, g.hEMaxS, g.hEHolds, g.hEReact,
        g.hETorps, g.hEJumps, g.hEOdds, g.hEIntel, g.hEAtt, g.hEGift,
        g.hTPlanet, g.hTExp, g.hTBucks, g.hTBank, g.hTHyper, g.hTFight, g.hTShield,
        g.hTAKills, g.hTMKills, g.hTNKills, g.hTOdds, g.hTMaxF, g.hTMaxS, g.hTMaxH,
        g.hTMaxR, g.hTMaxT, g.hTJumps, g.hTCargoQty, g.hIPrice, g.hIMax, g.hTmDay
    };
    for (size_t i = 0; i < sizeof(nums) / sizeof(nums[0]); i++) teos_limit(nums[i], 22);
    for (int i = 0; i < GAME_HDR_I32_COUNT; i++) teos_limit(g.hGCfgNum[i], 22);
}

static void teos_theme_register_listviews(void) {
    teos_style_listview(g.hPRatesLV);
    teos_style_listview(g.hTCargoLV);
    teos_style_listview(g.hILV);
}

static void teos_theme_register_tabs(void) {
    teos_theme_tab_control(g.hMainTab);
    teos_theme_tab_control(g.hPSubTab);
    teos_theme_tab_control(g.hESubTab);
    teos_theme_tab_control(g.hTSubTab);
    teos_theme_tab_control(g.hISubTab);
}

/* ------------------------------------------------------------------------- */
/* Custom TEOS DOS Color Preview Control                                     */
/* ------------------------------------------------------------------------- */

static LRESULT CALLBACK PreviewWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HBRUSH bg_br = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(hdc, &rc, bg_br);
        DeleteObject(bg_br);

        wchar_t text[2048];
        GetWindowTextW(hwnd, text, 2048);

        HFONT old_f = (HFONT)SelectObject(hdc, g.font_mono);
        SetBkMode(hdc, OPAQUE);
        COLORREF fg = RGB(0xAA, 0xAA, 0xAA), bg = RGB(0x00, 0x00, 0x00);

        TEXTMETRICW tm;
        GetTextMetricsW(hdc, &tm);
        int x = 6, y = 4;

        for (size_t i = 0; text[i]; i++) {
            if (text[i] == L'\r') continue;
            if (text[i] == L'\n') {
                x = 6; y += tm.tmHeight + 1;
                if (y > rc.bottom) break;
                continue;
            }
            if (text[i] == L'`' && text[i + 1]) {
                wchar_t n = text[i + 1];
                if ((n == L'r' || n == L'R') && text[i + 2] >= L'0' && text[i + 2] <= L'7') {
                    bg = teos_bg_color(text[i + 2]); i += 2; continue;
                }
                int ok = 0;
                COLORREF c = teos_fg_color(n, &ok);
                if (ok) { fg = c; i += 1; continue; }
                if (n == L'`') i += 1;
            }
            SetTextColor(hdc, fg);
            SetBkColor(hdc, bg);
            TextOutW(hdc, x, y, &text[i], 1);
            SIZE s;
            GetTextExtentPoint32W(hdc, &text[i], 1, &s);
            x += s.cx;
        }
        SelectObject(hdc, old_f);
        HPEN frame = CreatePen(PS_SOLID, 1, RGB(92, 68, 32));
        HPEN op = (HPEN)SelectObject(hdc, frame);
        HBRUSH ob = (HBRUSH)SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(hdc, 0, 0, rc.right, rc.bottom);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(frame);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void update_planet_preview(void) {
    wchar_t nm[128], tc[128], tr[128], d0[200], d1[200], comb[1024];
    GetWindowTextW(g.hPName, nm, 128);
    GetWindowTextW(g.hPTcName, tc, 128);
    GetWindowTextW(g.hPTraderName, tr, 128);
    GetWindowTextW(g.hPDesc[0], d0, 200);
    GetWindowTextW(g.hPDesc[1], d1, 200);
    swprintf(comb, 1024, L"%s  |  %s  |  %s\n%s\n%s", nm, tc, tr, d0, d1);
    SetWindowTextW(g.hPPreview, comb);
    InvalidateRect(g.hPPreview, NULL, TRUE);
}

static void update_ship_preview(void) {
    wchar_t mdl[128], lks[64], comb[256];
    GetWindowTextW(g.hSModel, mdl, 128);
    GetWindowTextW(g.hSLooks, lks, 64);
    swprintf(comb, 256, L"Model: %s    Looks: %s", mdl, lks);
    SetWindowTextW(g.hSPreview, comb);
    InvalidateRect(g.hSPreview, NULL, TRUE);
}

static void update_enemy_preview(void) {
    wchar_t t0[200], t1[200], t2[200], comb[700];
    GetWindowTextW(g.hETxt[0], t0, 200);
    GetWindowTextW(g.hETxt[1], t1, 200);
    GetWindowTextW(g.hETxt[2], t2, 200);
    swprintf(comb, 700, L"%s\n%s\n%s", t0, t1, t2);
    SetWindowTextW(g.hEPreview, comb);
    InvalidateRect(g.hEPreview, NULL, TRUE);
}

/* ------------------------------------------------------------------------- */
/* UI Helpers                                                                */
/* ------------------------------------------------------------------------- */

static HWND make_ctrl(const wchar_t *cls, const wchar_t *text, DWORD style,
                      DWORD ex_style, int x, int y, int w, int h,
                      HWND parent, int id, HFONT font) {
    DWORD st = style;
    int kind = 0;
    if (wcscmp(cls, L"BUTTON") == 0) {
        UINT t = st & BS_TYPEMASK;
        if (t == BS_PUSHBUTTON || t == BS_DEFPUSHBUTTON || t == BS_OWNERDRAW) {
            if (t != BS_OWNERDRAW) st = (st & ~BS_TYPEMASK) | BS_OWNERDRAW;
            kind = 1;
        } else if (t == BS_GROUPBOX) {
            kind = 2;
        }
    } else if (wcscmp(cls, L"EDIT") == 0) {
        kind = 3;
    }
    HWND ctrl = CreateWindowExW(ex_style, cls, text, st | WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                x, y, w, h, parent, (HMENU)(INT_PTR)id,
                                GetModuleHandleW(NULL), NULL);
    if (font) SendMessageW(ctrl, WM_SETFONT, (WPARAM)font, TRUE);
    if (kind == 1) teos_watch_button(ctrl);
    else if (kind == 2) teos_watch_groupbox(ctrl);
    else if (kind == 3) teos_watch_edit(ctrl);
    teos_style_control(ctrl);
    return ctrl;
}

static HWND make_panel(HWND parent, int x, int y, int w, int h, int visible) {
    /* Omit WS_CLIPCHILDREN on panels so BS_GROUPBOX interiors are erased cleanly */
    DWORD st = WS_CHILD | WS_CLIPSIBLINGS | (visible ? WS_VISIBLE : 0);
    HWND panel = CreateWindowExW(0, L"TeosPanel", NULL, st, x, y, w, h, parent, NULL, GetModuleHandleW(NULL), NULL);
    teos_style_control(panel);
    return panel;
}

/* Design rects are captured once, before the first layout pass moves anything. */
#define TEOS_DESIGN_MAX 480
static struct { HWND hwnd; int x, y, w, h; } g_design[TEOS_DESIGN_MAX];
static int g_design_n;
static int g_design_ready;

static void teos_remember_children(HWND parent, int skip_top_at) {
    if (!parent) return;
    for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        if (g_design_n >= TEOS_DESIGN_MAX) return;
        RECT r;
        GetWindowRect(c, &r);
        MapWindowPoints(NULL, parent, (POINT *)&r, 2);
        if (skip_top_at > 0 && r.top >= skip_top_at) continue;
        g_design[g_design_n].hwnd = c;
        g_design[g_design_n].x = r.left;
        g_design[g_design_n].y = r.top;
        g_design[g_design_n].w = r.right - r.left;
        g_design[g_design_n].h = r.bottom - r.top;
        g_design_n++;
    }
}

static int teos_design_of(HWND h, int *x, int *y, int *w, int *ht) {
    for (int i = 0; i < g_design_n; i++) {
        if (g_design[i].hwnd == h) {
            *x = g_design[i].x; *y = g_design[i].y; *w = g_design[i].w; *ht = g_design[i].h;
            return 1;
        }
    }
    return 0;
}

static void teos_design_bounds(HWND parent, int *x0, int *span, int *bottom) {
    int minx = 100000, maxr = 0, maxb = 0, n = 0;
    for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        int x, y, w, h;
        if (!teos_design_of(c, &x, &y, &w, &h)) continue;
        if (x < minx) minx = x;
        if (x + w > maxr) maxr = x + w;
        if (y + h > maxb) maxb = y + h;
        n++;
    }
    if (!n) { *x0 = 0; *span = 1; *bottom = 0; return; }
    *x0 = minx;
    *span = maxr - minx;
    if (*span < 1) *span = 1;
    *bottom = maxb + 18;
}

static int teos_scroll_pos(HWND panel) {
    return (int)(INT_PTR)GetPropW(panel, L"TeosScroll");
}

static void teos_set_scroll(HWND panel, int pos, int content_h) {
    RECT rc;
    GetClientRect(panel, &rc);
    int page = rc.bottom > 0 ? rc.bottom : 1;
    int maxs = content_h - page;
    if (maxs < 0) maxs = 0;
    if (pos < 0) pos = 0;
    if (pos > maxs) pos = maxs;
    SetPropW(panel, L"TeosScroll", (HANDLE)(INT_PTR)pos);
    SetPropW(panel, L"TeosContent", (HANDLE)(INT_PTR)content_h);
    SCROLLINFO si;
    memset(&si, 0, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = content_h > 1 ? content_h - 1 : 0;
    si.nPage = (UINT)page;
    si.nPos = pos;
    SetScrollInfo(panel, SB_VERT, &si, TRUE);
    ShowScrollBar(panel, SB_VERT, maxs > 0);
}

static int teos_keep_design_size(HWND h) {
    wchar_t cls[24];
    if (!GetClassNameW(h, cls, 24)) return 0;
    if (wcscmp(cls, L"Static") == 0) {
        RECT r;
        GetWindowRect(h, &r);
        return (r.bottom - r.top) <= 26;
    }
    if (wcscmp(cls, L"Button") != 0) return 0;
    UINT t = (UINT)(GetWindowLongW(h, GWL_STYLE) & BS_TYPEMASK);
    return t == BS_PUSHBUTTON || t == BS_DEFPUSHBUTTON || t == BS_AUTOCHECKBOX ||
           t == BS_CHECKBOX || t == BS_AUTORADIOBUTTON || t == BS_RADIOBUTTON || t == BS_3STATE;
}

static void teos_unclip_rows(HWND parent) {
    RECT rc;
    GetClientRect(parent, &rc);
    int sb = (GetWindowLongW(parent, GWL_STYLE) & WS_VSCROLL) ? GetSystemMetrics(SM_CXVSCROLL) : 0;
    int limit = rc.right - 8 - sb;
    if (limit < 60) return;
    typedef struct { HWND h; RECT r; int group; } RowItem;
    RowItem items[160];
    int n = 0;
    for (HWND c = GetWindow(parent, GW_CHILD); c && n < 160; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[24];
        GetClassNameW(c, cls, 24);
        int group = (wcscmp(cls, L"Button") == 0 &&
                     (GetWindowLongW(c, GWL_STYLE) & BS_TYPEMASK) == BS_GROUPBOX);
        RECT r;
        GetWindowRect(c, &r);
        MapWindowPoints(NULL, parent, (POINT *)&r, 2);
        items[n].h = c;
        items[n].r = r;
        items[n].group = group;
        n++;
    }
    for (int i = 1; i < n; i++) {
        RowItem key = items[i];
        int j = i - 1;
        while (j >= 0) {
            int dy = items[j].r.top - key.r.top;
            if (dy < 0) dy = -dy;
            int before = (items[j].r.top > key.r.top + 6) ||
                         (dy <= 6 && items[j].r.left > key.r.left);
            if (!before) break;
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = key;
    }
    for (int i = 0; i < n; i++) {
        if (items[i].group) continue;
        int left_bound = items[i].r.left;
        for (int k = 0; k < i; k++) {
            if (items[k].group) continue;
            int overlap = items[i].r.bottom < items[k].r.bottom ? items[i].r.bottom : items[k].r.bottom;
            int top = items[i].r.top > items[k].r.top ? items[i].r.top : items[k].r.top;
            if (overlap - top < 8) continue;
            int edge = items[k].r.right + 8;
            if (edge > left_bound) left_bound = edge;
        }
        if (items[i].r.left < left_bound) {
            int shift = left_bound - items[i].r.left;
            items[i].r.left += shift;
            items[i].r.right += shift;
        }
        if (items[i].r.right > limit) {
            wchar_t cls[24];
            GetClassNameW(items[i].h, cls, 24);
            int flexible = wcscmp(cls, L"Edit") == 0 || wcscmp(cls, L"ComboBox") == 0 ||
                           wcscmp(cls, L"Static") == 0;
            int nw = limit - items[i].r.left;
            int minw = flexible ? 48 : 24;
            if (nw >= minw) items[i].r.right = items[i].r.left + nw;
        }
        SetWindowPos(items[i].h, NULL, items[i].r.left, items[i].r.top,
                     items[i].r.right - items[i].r.left, items[i].r.bottom - items[i].r.top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

static void teos_place_scaled(HWND parent, int x0, int span, int view_x, int view_w, int scroll) {
    if (span < 1) span = 1;
    if (view_w < 80) view_w = 80;
    for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        int x, y, w, h;
        if (!teos_design_of(c, &x, &y, &w, &h)) continue;
        int nx = view_x + (x - x0) * view_w / span;
        int nw = w * view_w / span;
        if (nw < 18) nw = 18;
        if (teos_keep_design_size(c)) nw = w;
        SetWindowPos(c, NULL, nx, y - scroll, nw, h, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    teos_unclip_rows(parent);
}

static void teos_layout_scrollable(HWND panel) {
    if (!panel || !g_design_ready) return;
    RECT rc;
    GetClientRect(panel, &rc);
    int x0, span, content;
    teos_design_bounds(panel, &x0, &span, &content);
    if (content < 1) return;
    int pos = teos_scroll_pos(panel);
    teos_set_scroll(panel, pos, content);
    pos = teos_scroll_pos(panel);
    int sb = (content > rc.bottom) ? GetSystemMetrics(SM_CXVSCROLL) : 0;
    int view_w = rc.right - 12 - sb;
    teos_place_scaled(panel, x0, span, 6, view_w, pos);
}

static void teos_scroll_code(HWND panel, int code, int thumb) {
    if (!panel || !GetPropW(panel, L"TeosContent")) return;
    RECT rc;
    GetClientRect(panel, &rc);
    int content = (int)(INT_PTR)GetPropW(panel, L"TeosContent");
    int page = rc.bottom > 48 ? rc.bottom - 48 : rc.bottom;
    int pos = teos_scroll_pos(panel);
    switch (code) {
        case SB_LINEUP: pos -= 36; break;
        case SB_LINEDOWN: pos += 36; break;
        case SB_PAGEUP: pos -= page; break;
        case SB_PAGEDOWN: pos += page; break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: pos = thumb; break;
        case SB_TOP: pos = 0; break;
        case SB_BOTTOM: pos = content; break;
        default: return;
    }
    teos_set_scroll(panel, pos, content);
    layout_tab_contents();
}

static void set_status(const wchar_t *msg) {
    if (g.hStatus) SendMessageW(g.hStatus, SB_SETTEXTW, 0, (LPARAM)msg);
}

static int any_dirty(void) {
    return g.planets_dirty || g.ships_dirty || g.enemies_dirty || g.traders_dirty ||
           g.game_dirty || g.time_dirty;
}

static void update_tab_titles(void) {
    wchar_t t[6][48];
    swprintf(t[0], 48, L"Planets (%d)%s", g.planet_count, g.planets_dirty ? L" *" : L"");
    swprintf(t[1], 48, L"Ships (%d)%s",   g.ship_count,   g.ships_dirty   ? L" *" : L"");
    swprintf(t[2], 48, L"Enemies (%d)%s", g.enemy_count,  g.enemies_dirty ? L" *" : L"");
    swprintf(t[3], 48, L"Players (%d)%s", g.trader_count, g.traders_dirty ? L" *" : L"");
    swprintf(t[4], 48, L"Items%s",        g.game_dirty ? L" *" : L"");
    swprintf(t[5], 48, L"Time%s",         g.time_dirty ? L" *" : L"");
    TCITEMW ti = {0};
    ti.mask = TCIF_TEXT;
    for (int i = 0; i < 6; i++) {
        ti.pszText = t[i];
        TabCtrl_SetItem(g.hMainTab, i, &ti);
        if (g.hNavBtn[i]) InvalidateRect(g.hNavBtn[i], NULL, FALSE);
    }
}

static int teos_content_bottom(HWND hwnd) {
    RECT cr;
    GetClientRect(hwnd, &cr);
    int bottom = cr.bottom;
    if (g.hStatus) {
        RECT sr;
        GetWindowRect(g.hStatus, &sr);
        MapWindowPoints(NULL, hwnd, (POINT *)&sr, 2);
        if (sr.top > 0 && sr.top < bottom) bottom = sr.top;
    }
    return bottom;
}

static void layout_main_tab_panes(HWND hwnd) {
    RECT cr;
    GetClientRect(hwnd, &cr);
    int bottom = teos_content_bottom(hwnd);
    int px = TEOS_NAV_W;
    int py = TEOS_TOOLBAR_H;
    int pw = cr.right - px;
    int ph = bottom - py;
    if (pw < 200) pw = 200;
    if (ph < 200) ph = 200;
    for (int i = 0; i < 6; i++) {
        SetWindowPos(g.hPanes[i], HWND_TOP, px, py, pw, ph, SWP_NOACTIVATE);
    }
    if (g.hMainTab) ShowWindow(g.hMainTab, SW_HIDE);
}

#define TEOS_LAYOUT_M 12

static void teos_place_index_split(HWND pane, int sw, int top, int height) {
    HWND split = NULL;
    for (HWND c = GetWindow(pane, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[32];
        if (GetClassNameW(c, cls, 32) && wcscmp(cls, L"TeosSplit") == 0) { split = c; break; }
    }
    if (!split) {
        split = CreateWindowExW(0, L"TeosSplit", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                 0, 0, 8, 8, pane, NULL, GetModuleHandleW(NULL), NULL);
    }
    if (height < 40) height = 40;
    SetWindowPos(split, HWND_TOP, sw, top, TEOS_LAYOUT_M, height, SWP_NOACTIVATE);
}

static void subtab_content_rect(HWND parent, HWND htab, RECT *out) {
    RECT tr;
    GetWindowRect(htab, &tr);
    MapWindowPoints(NULL, parent, (POINT *)&tr, 2);
    *out = tr;
    TabCtrl_AdjustRect(htab, FALSE, out);
}

static void layout_sidebar_list_tab(HWND pane, HWND sidebar, HWND side_lbl, HWND list,
                                    int add_id, int sidebar_btns, HWND header,
                                    HWND apply_id_hwnd, HWND revert_hwnd,
                                    HWND htab, HWND sub_panels[], int sub_count,
                                    int extra_top) {
    RECT pr;
    GetClientRect(pane, &pr);
    int w = pr.right, h = pr.bottom;
    int sw = teos_index_span(w);
    int dx = sw + TEOS_LAYOUT_M;
    int dw = w - dx - TEOS_LAYOUT_M;
    if (dw < 360) dw = 360;

    int btn_h = 28;
    int list_top = TEOS_LAYOUT_M + extra_top;
    int footer = (sidebar_btns > 0) ? (sidebar_btns * (btn_h + 4) + 8) : 0;
    int side_h = h - list_top - TEOS_LAYOUT_M - footer;
    if (side_h < 120) side_h = 120;
    int list_inner = side_h - 40;
    if (list_inner < 48) list_inner = 48;

    if (sidebar) {
        SetWindowPos(sidebar, HWND_BOTTOM, TEOS_LAYOUT_M, list_top, sw - TEOS_LAYOUT_M, side_h,
                     SWP_NOACTIVATE);
        if (side_lbl) SetWindowPos(side_lbl, NULL, 14, 10, sw - 36, 16, SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(list, HWND_TOP, 8, 32, sw - TEOS_LAYOUT_M - 18, list_inner, SWP_NOZORDER | SWP_NOACTIVATE);
    } else {
        SetWindowPos(list, NULL, TEOS_LAYOUT_M, list_top, sw - TEOS_LAYOUT_M, side_h, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    if (add_id) {
        HWND add = GetDlgItem(pane, add_id);
        if (add) {
            int by = list_top + side_h + 6;
            SetWindowPos(add, HWND_TOP, TEOS_LAYOUT_M, by, sw - TEOS_LAYOUT_M, btn_h, SWP_NOACTIVATE);
        }
    }
    teos_place_index_split(pane, sw, list_top, h - list_top - TEOS_LAYOUT_M);

    int hy = TEOS_LAYOUT_M + extra_top;
    if (revert_hwnd) SetWindowPos(revert_hwnd, NULL, w - TEOS_LAYOUT_M - 96, hy, 96, 32, SWP_NOZORDER | SWP_NOACTIVATE);
    if (apply_id_hwnd) SetWindowPos(apply_id_hwnd, NULL, w - TEOS_LAYOUT_M - 96 - 8 - 140, hy, 140, 32, SWP_NOZORDER | SWP_NOACTIVATE);
    int hw = dw - 288;
    if (hw < 72) hw = 72;
    if (hw > dw - 24) hw = dw - 24;
    if (header) SetWindowPos(header, NULL, dx, hy + 4, hw, 26, SWP_NOZORDER | SWP_NOACTIVATE);

    if (htab || sub_count > 0) {
        int ty = hy + 40;
        int nav_h = 34;
        int base = 0, nbtn = 0;
        if (htab == g.hPSubTab) { base = ID_PSUB_BTN0; nbtn = 3; }
        else if (htab == g.hESubTab) { base = ID_ESUB_BTN0; nbtn = 2; }
        else if (htab == g.hTSubTab) { base = ID_TSUB_BTN0; nbtn = 2; }
        int bw = 210;
        if (nbtn > 0 && nbtn * bw > dw) bw = dw / nbtn;
        if (bw < 96) bw = 96;
        for (int i = 0; i < nbtn; i++) {
            HWND b = GetDlgItem(pane, base + i);
            if (b) SetWindowPos(b, HWND_TOP, dx + i * bw, ty, bw, nav_h, SWP_NOACTIVATE);
        }
        if (htab) ShowWindow(htab, SW_HIDE);
        int py = ty + nav_h + 8;
        int ph = h - py - TEOS_LAYOUT_M;
        if (ph < 120) ph = 120;
        for (int i = 0; i < sub_count; i++) {
            if (sub_panels[i]) {
                SetWindowPos(sub_panels[i], NULL, dx, py, dw, ph, SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }
    }
}

static void teos_dock_beside(HWND body, HWND edit, HWND left_ctl, HWND right_ctl, int left_w, int right_w) {
    if (!body || !edit || !left_ctl || !right_ctl) return;
    RECT br, er;
    GetClientRect(body, &br);
    GetWindowRect(edit, &er);
    MapWindowPoints(NULL, body, (POINT *)&er, 2);
    int sb = (GetWindowLongW(body, GWL_STYLE) & WS_VSCROLL) ? GetSystemMetrics(SM_CXVSCROLL) : 0;
    int right = br.right - 10 - sb;
    int gap = 8;
    int y = er.top;
    SetWindowPos(right_ctl, NULL, right - right_w, y, right_w, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(left_ctl, NULL, right - right_w - gap - left_w, y, left_w, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    int nw = (right - right_w - gap - left_w - 12) - er.left;
    if (nw < 80) nw = 80;
    SetWindowPos(edit, NULL, er.left, er.top, nw, er.bottom - er.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void layout_planet_subpanels(void) {
    RECT rc;
    GetClientRect(g.hPSubGen, &rc);
    int prev_h = 78;
    int bar_h = TEOS_COLOR_BAR_H;
    int body_h = rc.bottom - prev_h - bar_h - 16;
    if (body_h < 72) body_h = 72;
    if (g.hPGenBody) SetWindowPos(g.hPGenBody, HWND_BOTTOM, 0, 0, rc.right, body_h, SWP_NOACTIVATE);
    if (g.hPColorBar)
        SetWindowPos(g.hPColorBar, HWND_TOP, 8, body_h + 4, rc.right - 16, bar_h, SWP_NOACTIVATE);
    if (g.hPPreview)
        SetWindowPos(g.hPPreview, HWND_TOP, 8, body_h + bar_h + 8, rc.right - 16, prev_h, SWP_NOACTIVATE);
    teos_layout_scrollable(g.hPGenBody);
    teos_dock_beside(g.hPGenBody, g.hPTraderName, g.hPGenderM, g.hPGenderF, 72, 84);
    teos_layout_scrollable(g.hPSubAttr);

    GetClientRect(g.hPSubRates, &rc);
    int m = TEOS_LAYOUT_M;
    int row_y = rc.bottom - 40;
    if (row_y < m + 56) row_y = m + 56;
    int list_h = row_y - (m + 34) - 8;
    if (list_h < 48) list_h = 48;
    SetWindowPos(g.hPRatesShowAll, NULL, m, m, 240, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    HWND b100 = GetDlgItem(g.hPSubRates, ID_P_RATES_ALL100);
    HWND b0 = GetDlgItem(g.hPSubRates, ID_P_RATES_ALL0);
    int right = rc.right - m;
    SetWindowPos(b100, NULL, right - 148, m - 2, 148, 26, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(b0, NULL, right - 304, m - 2, 148, 26, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g.hPRatesLV, NULL, m, m + 32, rc.right - 2 * m, list_h, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g.hPRatesItemLbl, NULL, m, row_y + 4, right - m - 230, 20, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g.hPRatesEdit, NULL, right - 220, row_y + 2, 84, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    HWND setb = GetDlgItem(g.hPSubRates, ID_P_RATES_SET);
    SetWindowPos(setb, NULL, right - 128, row_y, 128, 26, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void layout_enemy_subpanels(void) {
    teos_layout_scrollable(g.hESubStats);
    RECT rc;
    GetClientRect(g.hESubText, &rc);
    int prev_h = 88;
    int bar_h = TEOS_COLOR_BAR_H;
    int body_h = rc.bottom - prev_h - bar_h - 16;
    if (body_h < 72) body_h = 72;
    if (g.hETextBody) SetWindowPos(g.hETextBody, HWND_BOTTOM, 0, 0, rc.right, body_h, SWP_NOACTIVATE);
    if (g.hEColorBar)
        SetWindowPos(g.hEColorBar, HWND_TOP, 8, body_h + 4, rc.right - 16, bar_h, SWP_NOACTIVATE);
    if (g.hEPreview)
        SetWindowPos(g.hEPreview, HWND_TOP, 8, body_h + bar_h + 8, rc.right - 16, prev_h, SWP_NOACTIVATE);
    teos_layout_scrollable(g.hETextBody);
}

static void layout_trader_ship_sub(void) {
    RECT rc;
    GetClientRect(g.hTSubShip, &rc);
    int m = 8;
    int top = 168;
    int row_h = 36;
    int list_top = top;
    int list_h = rc.bottom - list_top - row_h - m;
    if (list_h < 72) list_h = 72;
    int qty_y = list_top + list_h + 8;
    SetWindowPos(g.hTCargoLV, NULL, m, list_top, rc.right - 2 * m, list_h, SWP_NOZORDER | SWP_NOACTIVATE);
    int qty_x = rc.right - m - 210;
    if (qty_x < 360) qty_x = 360;
    SetWindowPos(g.hTCargoLbl, NULL, m, qty_y + 2, qty_x - m - 48, 20, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g.hTCargoQty, NULL, rc.right - m - 200, qty_y, 84, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    HWND setb = GetDlgItem(g.hTSubShip, ID_T_CARGO_SET);
    SetWindowPos(setb, NULL, rc.right - m - 108, qty_y - 2, 108, 26, SWP_NOZORDER | SWP_NOACTIVATE);
    HWND qlabel = FindWindowExW(g.hTSubShip, NULL, L"Static", L"Qty:");
    if (qlabel) SetWindowPos(qlabel, NULL, rc.right - m - 244, qty_y + 2, 40, 20, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void layout_items_sub(void) {
    RECT rc;
    GetClientRect(g.hISubItems, &rc);
    int m = 8;
    int editor_h = 108;
    int list_h = rc.bottom - editor_h - m;
    if (list_h < 64) list_h = 64;
    int ey = m + list_h + 4;
    SetWindowPos(g.hILV, HWND_BOTTOM, m, m, rc.right - 2 * m, list_h, SWP_NOACTIVATE);
    HWND box = NULL;
    for (HWND c = GetWindow(g.hISubItems, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) {
        wchar_t cls[16];
        if (GetClassNameW(c, cls, 16) && wcscmp(cls, L"Button") == 0 &&
            (GetWindowLongW(c, GWL_STYLE) & BS_TYPEMASK) == BS_GROUPBOX) { box = c; break; }
    }
    if (box) SetWindowPos(box, HWND_BOTTOM, m, ey, rc.right - 2 * m, editor_h - 8, SWP_NOACTIVATE);
    if (g.hILbl) SetWindowPos(g.hILbl, NULL, m + 12, ey + 16, rc.right - 2 * m - 24, 18, SWP_NOZORDER | SWP_NOACTIVATE);
    int row = ey + 42;
    int right = rc.right - m - 12;
    HWND name_lbl = FindWindowExW(g.hISubItems, NULL, L"Static", L"Name (max 25):");
    HWND price_lbl = FindWindowExW(g.hISubItems, NULL, L"Static", L"Base Price:");
    HWND max_lbl = FindWindowExW(g.hISubItems, NULL, L"Static", L"Max Hold:");
    if (name_lbl) SetWindowPos(name_lbl, NULL, m + 12, row + 2, 128, 18, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hIName) SetWindowPos(g.hIName, NULL, m + 144, row, (right - (m + 144)) / 2 - 70, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hIPrice) {
        RECT nr;
        GetWindowRect(g.hIName, &nr);
        MapWindowPoints(NULL, g.hISubItems, (POINT *)&nr, 2);
        if (price_lbl) SetWindowPos(price_lbl, NULL, nr.right + 12, row + 2, 72, 18, SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(g.hIPrice, NULL, nr.right + 88, row, 110, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    if (g.hIMax) {
        RECT pr;
        GetWindowRect(g.hIPrice, &pr);
        MapWindowPoints(NULL, g.hISubItems, (POINT *)&pr, 2);
        if (max_lbl) SetWindowPos(max_lbl, NULL, pr.right + 12, row + 2, 68, 18, SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(g.hIMax, NULL, pr.right + 84, row, 110, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    HWND upd = GetDlgItem(g.hISubItems, ID_I_UPDATE);
    HWND clr = GetDlgItem(g.hISubItems, ID_I_CLEAR);
    if (upd) SetWindowPos(upd, NULL, m + 12, ey + 70, 120, 26, SWP_NOZORDER | SWP_NOACTIVATE);
    if (clr) SetWindowPos(clr, NULL, m + 140, ey + 70, 110, 26, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void teos_place_ship_glyphs(void) {
    if (!g.hSLooks || !g.hSForm) return;
    RECT lr;
    GetWindowRect(g.hSLooks, &lr);
    MapWindowPoints(NULL, g.hSForm, (POINT *)&lr, 2);
    RECT fr;
    GetClientRect(g.hSForm, &fr);
    int need = GLYPH_COUNT * 30 + 8;
    int max_right = fr.right - 10 - need;
    if (lr.right > max_right && max_right > lr.left + 80) {
        SetWindowPos(g.hSLooks, NULL, lr.left, lr.top, max_right - lr.left, lr.bottom - lr.top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        lr.right = max_right;
    }
    int gx = lr.right + 8;
    for (int i = 0; i < GLYPH_COUNT; i++) {
        HWND b = GetDlgItem(g.hSForm, ID_S_GLYPH_BASE + i);
        if (b) SetWindowPos(b, NULL, gx, lr.top, 26, lr.bottom - lr.top, SWP_NOZORDER | SWP_NOACTIVATE);
        gx += 30;
    }
}

static void teos_place_ship_bulk(void) {
    if (!g.hSForm || !g.hSBulkBox) return;
    RECT fr;
    GetClientRect(g.hSForm, &fr);
    int scroll = teos_scroll_pos(g.hSForm);
    int sb = 0;
    int content = (int)(INT_PTR)GetPropW(g.hSForm, L"TeosContent");
    if (content > fr.bottom) sb = GetSystemMetrics(SM_CXVSCROLL);
    int x = 8;
    int w = fr.right - 16 - sb;
    if (w < 200) w = 200;
    int y = 508 - scroll;
    SetWindowPos(g.hSBulkBox, HWND_BOTTOM, x, y, w, 112, SWP_NOACTIVATE);
    if (g.hSBulkHint)
        SetWindowPos(g.hSBulkHint, NULL, x + 14, y + 22, w - 28, 34, SWP_NOZORDER | SWP_NOACTIVATE);
    int bw = 156, gap = 8, by = y + 64;
    HWND n = GetDlgItem(g.hSForm, ID_S_ALL_NORMAL);
    HWND a = GetDlgItem(g.hSForm, ID_S_ALL_ALLY);
    HWND m = GetDlgItem(g.hSForm, ID_S_ALL_MARAK);
    if (n) SetWindowPos(n, NULL, x + 14, by, bw, 30, SWP_NOZORDER | SWP_NOACTIVATE);
    if (a) SetWindowPos(a, NULL, x + 14 + bw + gap, by, bw, 30, SWP_NOZORDER | SWP_NOACTIVATE);
    if (m) SetWindowPos(m, NULL, x + 14 + (bw + gap) * 2, by, bw, 30, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void layout_tab_contents(void) {
    if (!g.hPanes[0]) return;
    if (!g_design_ready && g.hPGenBody) {
        teos_remember_children(g.hPGenBody, 0);
        teos_remember_children(g.hPSubAttr, 0);
        teos_remember_children(g.hSForm, 0);
        teos_remember_children(g.hESubStats, 0);
        teos_remember_children(g.hETextBody, 0);
        teos_remember_children(g.hTSubProf, 0);
        teos_remember_children(g.hTSubShip, 155);
        teos_remember_children(g.hISubConfig, 0);
        g_design_ready = 1;
    }
    HWND pp = g.hPanes[0];
    HWND subp[3] = { g.hPSubGen, g.hPSubAttr, g.hPSubRates };
    layout_sidebar_list_tab(pp, g.hPSidebar, g.hPSideLbl, g.hPList, ID_P_ADD, 1, g.hPHeader,
                            GetDlgItem(pp, ID_P_APPLY), GetDlgItem(pp, ID_P_REVERT),
                            g.hPSubTab, subp, 3, 0);
    layout_planet_subpanels();

    HWND ps = g.hPanes[1];
    {
        RECT pr;
        GetClientRect(ps, &pr);
        int w = pr.right, h = pr.bottom;
        int sw = teos_index_span(w);
        int top = TEOS_LAYOUT_M;
        int footer = 28 + 4 + 28 + 8;
        int side_h = h - top - TEOS_LAYOUT_M - footer;
        if (side_h < 120) side_h = 120;
        int list_inner = side_h - 40;
        if (list_inner < 48) list_inner = 48;
        if (g.hSSidebar) {
            SetWindowPos(g.hSSidebar, HWND_BOTTOM, TEOS_LAYOUT_M, top, sw - TEOS_LAYOUT_M, side_h, SWP_NOACTIVATE);
            if (g.hSSideLbl) SetWindowPos(g.hSSideLbl, NULL, 14, 10, sw - 36, 16, SWP_NOZORDER | SWP_NOACTIVATE);
            SetWindowPos(g.hSList, HWND_TOP, 8, 32, sw - TEOS_LAYOUT_M - 18, list_inner, SWP_NOZORDER | SWP_NOACTIVATE);
        } else {
            SetWindowPos(g.hSList, NULL, TEOS_LAYOUT_M, top, sw - TEOS_LAYOUT_M, side_h, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        int dx = sw + TEOS_LAYOUT_M;
        int form_top = TEOS_LAYOUT_M + 40;
        int bar_top = h - TEOS_LAYOUT_M - TEOS_COLOR_BAR_H;
        int form_h = bar_top - form_top - 10;
        if (form_h < 80) form_h = 80;
        if (g.hSForm)
            SetWindowPos(g.hSForm, HWND_TOP, dx, form_top, w - dx - TEOS_LAYOUT_M, form_h, SWP_NOACTIVATE);
        if (g.hSColorBar) {
            SetWindowPos(g.hSColorBar, HWND_TOP, dx, bar_top, w - dx - TEOS_LAYOUT_M, TEOS_COLOR_BAR_H, SWP_NOACTIVATE);
        }
        teos_layout_scrollable(g.hSForm);
        teos_place_ship_glyphs();
        teos_place_ship_bulk();
        HWND sadd = GetDlgItem(ps, ID_S_ADD);
        HWND sup = GetDlgItem(ps, ID_S_UP);
        HWND sdn = GetDlgItem(ps, ID_S_DOWN);
        int by = top + side_h + 6;
        SetWindowPos(sadd, HWND_TOP, TEOS_LAYOUT_M, by, sw - TEOS_LAYOUT_M, 28, SWP_NOACTIVATE);
        SetWindowPos(sup, HWND_TOP, TEOS_LAYOUT_M, by + 32, (sw - TEOS_LAYOUT_M - 6) / 2, 28, SWP_NOACTIVATE);
        SetWindowPos(sdn, HWND_TOP, TEOS_LAYOUT_M + (sw - TEOS_LAYOUT_M + 6) / 2, by + 32, (sw - TEOS_LAYOUT_M - 6) / 2, 28, SWP_NOACTIVATE);
        teos_place_index_split(ps, sw, top, h - top - TEOS_LAYOUT_M);
        int hy = TEOS_LAYOUT_M;
        SetWindowPos(GetDlgItem(ps, ID_S_REVERT), NULL, w - TEOS_LAYOUT_M - 96, hy, 96, 32, SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(GetDlgItem(ps, ID_S_APPLY), NULL, w - TEOS_LAYOUT_M - 244, hy, 140, 32, SWP_NOZORDER | SWP_NOACTIVATE);
        {
            int ship_dw = w - dx - TEOS_LAYOUT_M;
            int hw = ship_dw - 288;
            if (hw < 72) hw = 72;
            if (hw > ship_dw - 24) hw = ship_dw - 24;
            SetWindowPos(g.hSHeader, NULL, dx, hy + 4, hw, 26, SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

    HWND pe = g.hPanes[2];
    if (g.hEBanner) {
        RECT er;
        GetClientRect(pe, &er);
        int bw = er.right - 2 * TEOS_LAYOUT_M;
        if (bw < 240) bw = 240;
        SetWindowPos(g.hEBanner, NULL, TEOS_LAYOUT_M, TEOS_LAYOUT_M, bw, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    HWND esub[2] = { g.hESubStats, g.hESubText };
    layout_sidebar_list_tab(pe, g.hESidebar, g.hESideLbl, g.hEList, ID_E_ADD, 1, g.hEHeader,
                            GetDlgItem(pe, ID_E_APPLY), GetDlgItem(pe, ID_E_REVERT),
                            g.hESubTab, esub, 2, 26);
    layout_enemy_subpanels();

    HWND pt = g.hPanes[3];
    HWND tsub[2] = { g.hTSubProf, g.hTSubShip };
    layout_sidebar_list_tab(pt, g.hTSidebar, g.hTSideLbl, g.hTList, 0, 0, g.hTHeader,
                            GetDlgItem(pt, ID_T_APPLY), GetDlgItem(pt, ID_T_REVERT),
                            g.hTSubTab, tsub, 2, 0);
    teos_layout_scrollable(g.hTSubProf);
    teos_layout_scrollable(g.hTSubShip);
    layout_trader_ship_sub();

    HWND pi = g.hPanes[4];
    {
        RECT pr;
        GetClientRect(pi, &pr);
        int th = 34;
        int bw = 240;
        int row_w = pr.right - 2 * TEOS_LAYOUT_M;
        if (bw * 2 > row_w) bw = row_w / 2;
        for (int i = 0; i < 2; i++) {
            HWND b = GetDlgItem(pi, ID_ISUB_BTN0 + i);
            if (b) SetWindowPos(b, HWND_TOP, TEOS_LAYOUT_M + i * bw, TEOS_LAYOUT_M, bw, th, SWP_NOACTIVATE);
        }
        if (g.hISubTab) ShowWindow(g.hISubTab, SW_HIDE);
        int py = TEOS_LAYOUT_M + th + 10;
        int ph = pr.bottom - py - TEOS_LAYOUT_M;
        SetWindowPos(g.hISubItems, NULL, TEOS_LAYOUT_M, py, pr.right - 2 * TEOS_LAYOUT_M, ph, SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(g.hISubConfig, NULL, TEOS_LAYOUT_M, py, pr.right - 2 * TEOS_LAYOUT_M, ph, SWP_NOZORDER | SWP_NOACTIVATE);
        layout_items_sub();
        teos_layout_scrollable(g.hISubConfig);
    }

    HWND ptm = g.hPanes[5];
    {
        RECT pr;
        GetClientRect(ptm, &pr);
        int card_w = pr.right - 2 * TEOS_LAYOUT_M;
        if (card_w > 820) card_w = 820;
        int ox = TEOS_LAYOUT_M;
        HWND gb = GetWindow(ptm, GW_CHILD);
        while (gb) {
            wchar_t cls[16];
            if (GetClassNameW(gb, cls, 16) && wcscmp(cls, L"Button") == 0 &&
                (GetWindowLongW(gb, GWL_STYLE) & BS_TYPEMASK) == BS_GROUPBOX) {
                SetWindowPos(gb, NULL, ox, TEOS_LAYOUT_M, card_w, 150, SWP_NOZORDER | SWP_NOACTIVATE);
                break;
            }
            gb = GetWindow(gb, GW_HWNDNEXT);
        }
    }
}

static void update_section_chrome(int idx) {
    static const wchar_t *title[6] = {
        L"Planets", L"Ships", L"Enemies", L"Players", L"Items", L"Time"
    };
    static const wchar_t *sub[6] = {
        L"Worlds, ports, ownership, and trade",
        L"Hulls, pricing, specs, and who may buy them",
        L"Computer opponents, combat stats, and dialogue",
        L"Pilots, balances, ships, and cargo holds",
        L"Commodities and the TEOS configure header",
        L"The maintenance clock stored in time.dat"
    };
    if (idx < 0 || idx > 5) return;
    if (g.hAppTitle) SetWindowTextW(g.hAppTitle, title[idx]);
    if (g.hAppSubtitle) SetWindowTextW(g.hAppSubtitle, sub[idx]);
    for (int i = 0; i < 6; i++) if (g.hNavBtn[i]) InvalidateRect(g.hNavBtn[i], NULL, FALSE);
    if (g.hNav) InvalidateRect(g.hNav, NULL, FALSE);
}

static void switch_main_tab(int idx) {
    for (int i = 0; i < 6; i++) ShowWindow(g.hPanes[i], i == idx ? SW_SHOW : SW_HIDE);
    update_section_chrome(idx);
    if (idx >= 0 && idx < 6) {
        RedrawWindow(g.hPanes[idx], NULL, NULL,
                     RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
}

/* ------------------------------------------------------------------------- */
/* Directory Loading                                                         */
/* ------------------------------------------------------------------------- */

static void detect_default_dir(wchar_t *out, size_t cap) {
    wchar_t exe[MAX_PATH], cur[MAX_PATH], parent[MAX_PATH];
    GetCurrentDirectoryW(MAX_PATH, cur);
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    wchar_t *sl = wcsrchr(exe, L'\\');
    if (sl) *sl = L'\0';
    wcsncpy(parent, exe, MAX_PATH - 1); parent[MAX_PATH - 1] = L'\0';
    sl = wcsrchr(parent, L'\\');
    if (sl) *sl = L'\0';

    const wchar_t *cands[3] = { cur, exe, parent };
    for (int i = 0; i < 3; i++) {
        wchar_t tp[MAX_PATH], ts[MAX_PATH];
        swprintf(tp, MAX_PATH, L"%s\\planets.dat", cands[i]);
        swprintf(ts, MAX_PATH, L"%s\\ship.dat", cands[i]);
        if (GetFileAttributesW(tp) != INVALID_FILE_ATTRIBUTES ||
            GetFileAttributesW(ts) != INVALID_FILE_ATTRIBUTES) {
            wcsncpy(out, cands[i], cap - 1); out[cap - 1] = L'\0';
            return;
        }
    }
    wcsncpy(out, cur, cap - 1); out[cap - 1] = L'\0';
}

static void load_directory(const wchar_t *dir) {
    wcsncpy(g.data_dir, dir, MAX_PATH - 1); g.data_dir[MAX_PATH - 1] = L'\0';
    SetWindowTextW(g.hDirLabel, g.data_dir);

    free(g.planets); g.planets = NULL; g.planet_count = g.planet_cap = g.has_planets = 0;
    free(g.ships);   g.ships   = NULL; g.ship_count   = g.ship_cap   = g.has_ships   = 0;
    free(g.enemies); g.enemies = NULL; g.enemy_count  = g.enemy_cap  = g.has_enemies = 0;
    free(g.traders); g.traders = NULL; g.trader_count = g.trader_cap = g.has_traders = 0;
    g.has_game = g.has_time = 0;

    swprintf(g.planets_path, MAX_PATH, L"%s\\planets.dat",  g.data_dir);
    swprintf(g.ships_path,   MAX_PATH, L"%s\\ship.dat",     g.data_dir);
    swprintf(g.enemies_path, MAX_PATH, L"%s\\enemies.dat",  g.data_dir);
    swprintf(g.traders_path, MAX_PATH, L"%s\\trader.dat",   g.data_dir);
    swprintf(g.game_path,    MAX_PATH, L"%s\\game.dat",     g.data_dir);
    swprintf(g.time_path,    MAX_PATH, L"%s\\time.dat",     g.data_dir);

    wchar_t errs[1024] = L"";
    size_t sz = 0;
    uint8_t *buf = NULL;

    /* game.dat (load first so item names populate everywhere) */
    if ((buf = read_entire_file(g.game_path, &sz)) != NULL) {
        if (sz == GAME_REC_SIZE && validate_game_rec((const GameRec *)buf)) {
            memcpy(g.game.raw, buf, GAME_REC_SIZE);
            g.has_game = 1;
        } else {
            wcscat(errs, L"game.dat: invalid size or malformed items.\n");
        }
        free(buf);
    }
    extract_game_items(&g.game, g.has_game, g.items);

    /* planets.dat */
    if ((buf = read_entire_file(g.planets_path, &sz)) != NULL) {
        if (sz % PLANET_REC_SIZE == 0) {
            int cnt = (int)(sz / PLANET_REC_SIZE), ok = 1;
            for (int i = 0; i < cnt; i++)
                if (!validate_planet_rec((const PlanetRec *)(buf + (size_t)i * PLANET_REC_SIZE))) { ok = 0; break; }
            if (ok) { g.planets = (PlanetRec *)buf; buf = NULL; g.planet_count = g.planet_cap = cnt; g.has_planets = 1; }
            else wcscat(errs, L"planets.dat: malformed string length.\n");
        } else wcscat(errs, L"planets.dat: invalid size.\n");
        free(buf);
    }

    /* ship.dat */
    if ((buf = read_entire_file(g.ships_path, &sz)) != NULL) {
        if (sz % SHIP_REC_SIZE == 0) {
            int cnt = (int)(sz / SHIP_REC_SIZE), ok = 1;
            for (int i = 0; i < cnt; i++)
                if (!validate_ship_rec((const ShipRec *)(buf + (size_t)i * SHIP_REC_SIZE))) { ok = 0; break; }
            if (ok) { g.ships = (ShipRec *)buf; buf = NULL; g.ship_count = g.ship_cap = cnt; g.has_ships = 1; }
            else wcscat(errs, L"ship.dat: malformed string length.\n");
        } else wcscat(errs, L"ship.dat: invalid size.\n");
        free(buf);
    }

    /* enemies.dat */
    if ((buf = read_entire_file(g.enemies_path, &sz)) != NULL) {
        if (sz % ENEMY_REC_SIZE == 0) {
            int cnt = (int)(sz / ENEMY_REC_SIZE), ok = 1;
            for (int i = 0; i < cnt; i++)
                if (!validate_enemy_rec((const EnemyRec *)(buf + (size_t)i * ENEMY_REC_SIZE))) { ok = 0; break; }
            if (ok) { g.enemies = (EnemyRec *)buf; buf = NULL; g.enemy_count = g.enemy_cap = cnt; g.has_enemies = 1; }
            else wcscat(errs, L"enemies.dat: malformed string length (NPC/Enemies tab will be empty).\n");
        } else wcscat(errs, L"enemies.dat: invalid size (NPC/Enemies tab will be empty).\n");
        free(buf);
    }
    if (!g.has_enemies && GetFileAttributesW(g.enemies_path) == INVALID_FILE_ATTRIBUTES) {
        wcscat(errs, L"enemies.dat: file not found in this folder.\n");
    }

    /* trader.dat */
    if ((buf = read_entire_file(g.traders_path, &sz)) != NULL) {
        if (sz % TRADER_REC_SIZE == 0) {
            int cnt = (int)(sz / TRADER_REC_SIZE), ok = 1;
            for (int i = 0; i < cnt; i++)
                if (!validate_trader_rec((const TraderRec *)(buf + (size_t)i * TRADER_REC_SIZE))) { ok = 0; break; }
            if (ok) { g.traders = (TraderRec *)buf; buf = NULL; g.trader_count = g.trader_cap = cnt; g.has_traders = 1; }
            else wcscat(errs, L"trader.dat: malformed string length.\n");
        } else wcscat(errs, L"trader.dat: invalid size.\n");
        free(buf);
    }

    /* time.dat */
    g.game_day = 1;
    g.has_time = load_time_dat(g.time_path, &g.game_day);

    g.planets_dirty = g.ships_dirty = g.enemies_dirty = g.traders_dirty = 0;
    g.game_dirty = g.time_dirty = 0;

    g.sel_planet = g.planet_count > 0 ? 0 : -1;
    g.sel_ship   = g.ship_count   > 0 ? 0 : -1;
    g.sel_enemy  = g.enemy_count  > 0 ? 0 : -1;
    g.sel_trader = g.trader_count > 0 ? 0 : -1;
    g.sel_item = 0; g.sel_rate_item = 0; g.sel_cargo_item = 0;

    refresh_planet_list(); if (g.sel_planet >= 0) load_planet_form(0);
    refresh_ship_list();   if (g.sel_ship   >= 0) load_ship_form(0);
    refresh_enemy_list();  if (g.sel_enemy  >= 0) load_enemy_form(0);
    refresh_trader_list(); if (g.sel_trader >= 0) load_trader_form(0);
    refresh_items_lv();    load_item_form(0);
    load_game_config_form();

    g.suppress_notify = 1;
    teos_put_num(g.hTmDay, g.game_day, 0);
    g.suppress_notify = 0;
    SetWindowTextW(g.hTmInfo, g.has_time ? L"Loaded time.dat successfully." : L"time.dat not found in folder.");

    update_tab_titles();
    wchar_t st[320];
    swprintf(st, 320, L"Loaded %d planets, %d ships, %d NPCs, %d players from %s",
             g.planet_count, g.ship_count, g.enemy_count, g.trader_count, g.data_dir);
    set_status(st);
    if (errs[0]) MessageBoxW(g.hwnd, errs, L"Load Error", MB_ICONERROR);
}

/* ------------------------------------------------------------------------- */
/* Interactive GUI TEOS Color & Symbol Editor Dialog                         */
/* ------------------------------------------------------------------------- */

typedef struct {
    const wchar_t *code;
    const wchar_t *name;
    int crt;
    COLORREF rgb;
    COLORREF text_rgb;
} ColorSwatch;

/* Turbo Pascal 7 CRT order. planets.exe draws these exact 16 text colors.
   The TEOS code is not the CRT number: `0 is light green, `* is black. */
static const ColorSwatch FG_SWATCHES[17] = {
    { L"`*", L"Black",         0,  RGB(0x00,0x00,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`1", L"Blue",          1,  RGB(0x00,0x00,0xAA), RGB(0xFF,0xFF,0xFF) },
    { L"`2", L"Green",         2,  RGB(0x00,0xAA,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`3", L"Cyan",          3,  RGB(0x00,0xAA,0xAA), RGB(0xFF,0xFF,0xFF) },
    { L"`4", L"Red",           4,  RGB(0xAA,0x00,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`5", L"Magenta",       5,  RGB(0xAA,0x00,0xAA), RGB(0xFF,0xFF,0xFF) },
    { L"`6", L"Brown",         6,  RGB(0xAA,0x55,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`7", L"Light Gray",    7,  RGB(0xAA,0xAA,0xAA), RGB(0x00,0x00,0x00) },
    { L"`8", L"Dark Gray",     8,  RGB(0x55,0x55,0x55), RGB(0xFF,0xFF,0xFF) },
    { L"`9", L"Light Blue",    9,  RGB(0x55,0x55,0xFF), RGB(0x00,0x00,0x00) },
    { L"`0", L"Light Green",  10,  RGB(0x55,0xFF,0x55), RGB(0x00,0x00,0x00) },
    { L"`!", L"Light Cyan",   11,  RGB(0x55,0xFF,0xFF), RGB(0x00,0x00,0x00) },
    { L"`@", L"Light Red",    12,  RGB(0xFF,0x55,0x55), RGB(0x00,0x00,0x00) },
    { L"`#", L"Light Magenta",13,  RGB(0xFF,0x55,0xFF), RGB(0x00,0x00,0x00) },
    { L"`$", L"Yellow",       14,  RGB(0xFF,0xFF,0x55), RGB(0x00,0x00,0x00) },
    { L"`%", L"White",        15,  RGB(0xFF,0xFF,0xFF), RGB(0x00,0x00,0x00) },
    { L"`b", L"Blink",        -1,  RGB(0xFF,0x55,0x55), RGB(0xFF,0xFF,0x55) },
};

static const ColorSwatch BG_SWATCHES[8] = {
    { L"`r0", L"Black",      0, RGB(0x00,0x00,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`r1", L"Blue",       1, RGB(0x00,0x00,0xAA), RGB(0xFF,0xFF,0xFF) },
    { L"`r2", L"Green",      2, RGB(0x00,0xAA,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`r3", L"Cyan",       3, RGB(0x00,0xAA,0xAA), RGB(0xFF,0xFF,0xFF) },
    { L"`r4", L"Red",        4, RGB(0xAA,0x00,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`r5", L"Magenta",    5, RGB(0xAA,0x00,0xAA), RGB(0xFF,0xFF,0xFF) },
    { L"`r6", L"Brown",      6, RGB(0xAA,0x55,0x00), RGB(0xFF,0xFF,0xFF) },
    { L"`r7", L"Light Gray", 7, RGB(0xAA,0xAA,0xAA), RGB(0x00,0x00,0x00) },
};

static void teos_paint_palette_chip(HDC hdc, const RECT *rc, COLORREF fill, COLORREF text,
                                    const wchar_t *label, UINT state) {
    RECT r = *rc;
    InflateRect(&r, -1, -1);
    int hot = (state & (ODS_SELECTED | ODS_FOCUS)) != 0;
    COLORREF edge = hot ? g_th.c.accent : RGB(32, 32, 32);
    if (!hot && fill == RGB(0, 0, 0)) edge = RGB(96, 96, 96);
    if (!hot && fill == RGB(0xFF, 0xFF, 0xFF)) edge = RGB(160, 160, 160);
    teos_fill_round_rect(hdc, &r, fill, edge, 8);
    if (label && label[0] && (rc->bottom - rc->top) >= 30) {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, text);
        HFONT f = g.font_caption ? g.font_caption : g.font_ui;
        HFONT of = f ? (HFONT)SelectObject(hdc, f) : NULL;
        RECT tr = r;
        InflateRect(&tr, -6, -4);
        RECT measure = tr;
        DrawTextW(hdc, label, -1, &measure, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
        int th = measure.bottom - measure.top;
        int boxh = tr.bottom - tr.top;
        if (th < boxh) tr.top += (boxh - th) / 2;
        DrawTextW(hdc, label, -1, &tr, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
        if (of) SelectObject(hdc, of);
    }
}

static void teos_tip_add(HWND tip, HWND owner, HWND ctrl, const wchar_t *text) {
    if (!tip || !ctrl || !text) return;
    TOOLINFOW ti;
    memset(&ti, 0, sizeof(ti));
    ti.cbSize = sizeof(ti);
    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = owner;
    ti.uId = (UINT_PTR)ctrl;
    ti.lpszText = (LPWSTR)text;
    SendMessageW(tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

static HWND teos_make_tip(HWND owner) {
    HWND tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                               WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
                               CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                               owner, NULL, GetModuleHandleW(NULL), NULL);
    if (tip) {
        SetWindowPos(tip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SendMessageW(tip, TTM_SETMAXTIPWIDTH, 0, 320);
    }
    return tip;
}

static const wchar_t *CD_SYMBOLS[16] = {
    L"\x00AB", L"\x00BB", L"\x2261", L"\x25A0", L"\x2580", L"\x2584", L"\x2588", L"\x2500",
    L"\x2502", L"\x250C", L"\x2510", L"\x2514", L"\x2518", L"\x251C", L"\x2524", L"\x221E"
};

static int teos_is_under(HWND h, HWND ancestor) {
    while (h) {
        if (h == ancestor) return 1;
        h = GetParent(h);
    }
    return 0;
}

static void teos_after_color_insert(HWND target) {
    if (!target) return;
    if (teos_is_under(target, g.hPSubGen)) update_planet_preview();
    else if (target == g.hSModel || target == g.hSLooks) update_ship_preview();
    else if (teos_is_under(target, g.hESubText)) update_enemy_preview();
}

static void teos_insert_color_code(const wchar_t *code) {
    HWND t = g.hLastColorEdit;
    if (!t || !IsWindow(t) || !code) {
        set_status(L"Click inside a name, description, or dialogue field, then pick a color.");
        return;
    }
    SetFocus(t);
    SendMessageW(t, EM_REPLACESEL, TRUE, (LPARAM)code);
    teos_after_color_insert(t);
    set_status(L"Inserted TEOS color code into the active field.");
}

static void teos_layout_color_bar(HWND bar) {
    RECT rc;
    GetClientRect(bar, &rc);
    HWND text_lbl = GetDlgItem(bar, 97);
    HWND fill_lbl = GetDlgItem(bar, 98);
    HWND more = GetDlgItem(bar, 99);
    if (more) SetWindowPos(more, NULL, rc.right - 102, 6, 92, 26, SWP_NOZORDER | SWP_NOACTIVATE);
    int right = rc.right - 112;
    int x0 = 10;
    int lab_w = 72;
    if (text_lbl) SetWindowPos(text_lbl, NULL, x0, 6, lab_w, 16, SWP_NOZORDER | SWP_NOACTIVATE);
    if (fill_lbl) SetWindowPos(fill_lbl, NULL, x0, 34, lab_w, 16, SWP_NOZORDER | SWP_NOACTIVATE);
    int fg_x = x0 + lab_w + 4;
    int fg_span = right - fg_x;
    if (fg_span < 17 * 12) fg_span = 17 * 12;
    int fg_w = fg_span / 17;
    if (fg_w < 12) fg_w = 12;
    for (int i = 0; i < 17; i++) {
        HWND b = GetDlgItem(bar, CBAR_FG0 + i);
        if (b) SetWindowPos(b, NULL, fg_x + i * fg_w, 4, fg_w - 2, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    int bg_w = fg_span / 8;
    if (bg_w < 18) bg_w = 18;
    for (int i = 0; i < 8; i++) {
        HWND b = GetDlgItem(bar, CBAR_BG0 + i);
        if (b) SetWindowPos(b, NULL, fg_x + i * bg_w, 32, bg_w - 3, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

static LRESULT CALLBACK ColorBarWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            HDC hdc = (HDC)wp;
            FillRect(hdc, &rc, g_th.br_surface_alt);
            HBRUSH ab = CreateSolidBrush(g_th.c.accent);
            RECT stripe = { 0, 0, 4, rc.bottom };
            FillRect(hdc, &stripe, ab);
            DeleteObject(ab);
            HPEN pen = CreatePen(PS_SOLID, 1, g_th.c.border);
            HPEN op = (HPEN)SelectObject(hdc, pen);
            MoveToEx(hdc, 0, 0, NULL);
            LineTo(hdc, rc.right, 0);
            SelectObject(hdc, op);
            DeleteObject(pen);
            return 1;
        }
        case WM_SIZE:
            teos_layout_color_bar(hwnd);
            return 0;
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
            int id = (int)dis->CtlID;
            const ColorSwatch *sw = NULL;
            if (id >= CBAR_FG0 && id < CBAR_FG0 + 17) sw = &FG_SWATCHES[id - CBAR_FG0];
            else if (id >= CBAR_BG0 && id < CBAR_BG0 + 8) sw = &BG_SWATCHES[id - CBAR_BG0];
            if (sw) {
                teos_paint_palette_chip(dis->hDC, &dis->rcItem, sw->rgb, sw->text_rgb, NULL, dis->itemState);
                return TRUE;
            }
            if (teos_handle_draw_item(dis)) return TRUE;
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == 99) {
                open_color_editor(g.hLastColorEdit, g.lastColorMax, g.lastColorLabel);
                return 0;
            }
            if (id >= CBAR_FG0 && id < CBAR_FG0 + 17) {
                teos_insert_color_code(FG_SWATCHES[id - CBAR_FG0].code);
                return 0;
            }
            if (id >= CBAR_BG0 && id < CBAR_BG0 + 8) {
                teos_insert_color_code(BG_SWATCHES[id - CBAR_BG0].code);
                return 0;
            }
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
            if (r) return r;
            break;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND teos_create_color_bar(HWND parent) {
    HWND bar = CreateWindowExW(0, L"TeosColorBar", NULL,
                               WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                               0, 0, 400, TEOS_COLOR_BAR_H, parent, NULL,
                               GetModuleHandleW(NULL), NULL);
    make_ctrl(L"STATIC", L"Text", SS_LEFT, 0, 0, 0, 10, 10, bar, 97, g.font_caption ? g.font_caption : g.font_ui);
    make_ctrl(L"STATIC", L"Fill", SS_LEFT, 0, 0, 0, 10, 10, bar, 98, g.font_caption ? g.font_caption : g.font_ui);
    make_ctrl(L"BUTTON", L"Colors\u2026", BS_PUSHBUTTON, 0, 0, 0, 92, 26, bar, 99, g.font_ui);
    static wchar_t tips[80][180];
    static int tip_slot = 0;
    HWND tip = teos_make_tip(bar);
    for (int i = 0; i < 17 && tip_slot < 80; i++) {
        HWND b = make_ctrl(L"BUTTON", L"", BS_OWNERDRAW, 0, 0, 0, 10, 10, bar, CBAR_FG0 + i, g.font_mono);
        int slot = tip_slot++;
        if (FG_SWATCHES[i].crt < 0)
            swprintf(tips[slot], 180, L"Blink\nInserts %s. Text after this code flashes.", FG_SWATCHES[i].code);
        else
            swprintf(tips[slot], 180, L"%s\nInserts %s\nTurbo Pascal text color %d.",
                     FG_SWATCHES[i].name, FG_SWATCHES[i].code, FG_SWATCHES[i].crt);
        teos_tip_add(tip, bar, b, tips[slot]);
    }
    for (int i = 0; i < 8 && tip_slot < 80; i++) {
        HWND b = make_ctrl(L"BUTTON", L"", BS_OWNERDRAW, 0, 0, 0, 10, 10, bar, CBAR_BG0 + i, g.font_mono);
        int slot = tip_slot++;
        swprintf(tips[slot], 180, L"%s background\nInserts %s\nTurbo Pascal background %d.",
                 BG_SWATCHES[i].name, BG_SWATCHES[i].code, BG_SWATCHES[i].crt);
        teos_tip_add(tip, bar, b, tips[slot]);
    }
    teos_layout_color_bar(bar);
    return bar;
}

typedef struct {
    HWND target_edit;
    int  max_bytes;
    HWND hEdit, hCounter, hPreview, hHint, hFgLabel, hBgLabel, hSymLabel, hBlinkNote;
    HWND hFg[17], hBg[8], hSym[16];
    HWND hStrip, hOk, hCancel;
    int  accepted;
} ColorDlgCtx;

static ColorDlgCtx *g_cd = NULL;

static void cd_refresh(ColorDlgCtx *ctx) {
    wchar_t buf[512];
    GetWindowTextW(ctx->hEdit, buf, 512);
    SetWindowTextW(ctx->hPreview, buf);
    InvalidateRect(ctx->hPreview, NULL, TRUE);

    BOOL used_def = FALSE;
    int wlen = (int)wcslen(buf);
    int blen = wlen > 0 ? WideCharToMultiByte(437, WC_NO_BEST_FIT_CHARS, buf, wlen, NULL, 0, NULL, &used_def) : 0;
    wchar_t cnt[96];
    if (used_def || (wlen > 0 && blen <= 0)) {
        swprintf(cnt, 96, L"NON-CP437 CHAR / %d bytes max", ctx->max_bytes);
    } else {
        swprintf(cnt, 96, L"%d / %d CP437 bytes%s", blen, ctx->max_bytes, blen > ctx->max_bytes ? L" (TOO LONG!)" : L"");
    }
    SetWindowTextW(ctx->hCounter, cnt);
}

static void layout_color_dlg(HWND hdlg) {
    if (!g_cd || !g_cd->hPreview) return;
    RECT rc;
    GetClientRect(hdlg, &rc);
    int m = 18;
    int w = rc.right - 2 * m;
    if (w < 240) w = 240;
    int y = 12;
    if (g_cd->hHint) SetWindowPos(g_cd->hHint, NULL, m, y, w, 34, SWP_NOZORDER | SWP_NOACTIVATE);
    y += 40;
    SetWindowPos(g_cd->hPreview, NULL, m, y, w, 96, SWP_NOZORDER | SWP_NOACTIVATE);
    y += 104;
    int counter_w = 210;
    SetWindowPos(g_cd->hEdit, NULL, m, y, w - counter_w - 8, 26, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(g_cd->hCounter, NULL, m + w - counter_w, y + 4, counter_w, 20, SWP_NOZORDER | SWP_NOACTIVATE);
    y += 38;
    if (g_cd->hFgLabel) SetWindowPos(g_cd->hFgLabel, NULL, m, y, w, 18, SWP_NOZORDER | SWP_NOACTIVATE);
    y += 22;
    int gap = 8;
    int cols = (w >= 720) ? 8 : 4;
    int chip_w = (w - gap * (cols - 1)) / cols;
    if (chip_w < 48) chip_w = 48;
    int chip_h = 44;
    for (int i = 0; i < 16; i++) {
        int col = i % cols;
        int row = i / cols;
        if (g_cd->hFg[i])
            SetWindowPos(g_cd->hFg[i], NULL, m + col * (chip_w + gap), y + row * (chip_h + gap),
                         chip_w, chip_h, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    int rows = (16 + cols - 1) / cols;
    y += rows * (chip_h + gap) + 6;
    if (g_cd->hFg[16])
        SetWindowPos(g_cd->hFg[16], NULL, m, y, chip_w, chip_h, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_cd->hBlinkNote)
        SetWindowPos(g_cd->hBlinkNote, NULL, m + chip_w + 12, y + 4, w - chip_w - 12, chip_h - 4, SWP_NOZORDER | SWP_NOACTIVATE);
    y += chip_h + 14;
    if (g_cd->hBgLabel) SetWindowPos(g_cd->hBgLabel, NULL, m, y, w, 18, SWP_NOZORDER | SWP_NOACTIVATE);
    y += 22;
    int bg_cols = (w >= 720) ? 8 : 4;
    int bg_w = (w - gap * (bg_cols - 1)) / bg_cols;
    for (int i = 0; i < 8; i++) {
        int col = i % bg_cols;
        int row = i / bg_cols;
        if (g_cd->hBg[i])
            SetWindowPos(g_cd->hBg[i], NULL, m + col * (bg_w + gap), y + row * (chip_h + gap),
                         bg_w, chip_h, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    y += ((8 + bg_cols - 1) / bg_cols) * (chip_h + gap) + 8;
    if (g_cd->hSymLabel) SetWindowPos(g_cd->hSymLabel, NULL, m, y, w, 18, SWP_NOZORDER | SWP_NOACTIVATE);
    y += 22;
    int sym = 34;
    int per = (w + 6) / (sym + 6);
    if (per < 1) per = 1;
    if (per > 16) per = 16;
    for (int i = 0; i < 16; i++) {
        int col = i % per;
        int row = i / per;
        if (g_cd->hSym[i])
            SetWindowPos(g_cd->hSym[i], NULL, m + col * (sym + 6), y + row * (sym + 6),
                         sym, 28, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    int fy = rc.bottom - 46;
    int sym_bottom = y + ((16 + per - 1) / per) * (sym + 6);
    if (fy < sym_bottom) fy = sym_bottom;
    if (g_cd->hStrip) SetWindowPos(g_cd->hStrip, NULL, m, fy, 168, 30, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_cd->hCancel) SetWindowPos(g_cd->hCancel, NULL, m + w - 100, fy, 100, 30, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_cd->hOk) SetWindowPos(g_cd->hOk, NULL, m + w - 214, fy, 106, 30, SWP_NOZORDER | SWP_NOACTIVATE);
}

static LRESULT CALLBACK ColorDlgProc(HWND hdlg, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
            int id = (int)dis->CtlID;
            const ColorSwatch *sw = NULL;
            if (id >= ID_CD_FG_BASE && id < ID_CD_FG_BASE + 17) sw = &FG_SWATCHES[id - ID_CD_FG_BASE];
            else if (id >= ID_CD_BG_BASE && id < ID_CD_BG_BASE + 8) sw = &BG_SWATCHES[id - ID_CD_BG_BASE];
            if (sw) {
                teos_paint_palette_chip(dis->hDC, &dis->rcItem, sw->rgb, sw->text_rgb, sw->name, dis->itemState);
                return TRUE;
            }
            if (teos_handle_draw_item(dis)) return TRUE;
            break;
        }
        case WM_ERASEBKGND: {
            RECT rc;
            GetClientRect(hdlg, &rc);
            FillRect((HDC)wp, &rc, g_th.br_window);
            return 1;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORDLG: {
            LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
            if (r) return r;
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp), code = HIWORD(wp);
            if (!g_cd) break;
            if (id == ID_CD_EDIT && code == EN_CHANGE) {
                cd_refresh(g_cd);
                return 0;
            }
            if (id >= ID_CD_FG_BASE && id < ID_CD_FG_BASE + 17) {
                SendMessageW(g_cd->hEdit, EM_REPLACESEL, TRUE, (LPARAM)FG_SWATCHES[id - ID_CD_FG_BASE].code);
                SetFocus(g_cd->hEdit);
                cd_refresh(g_cd);
                return 0;
            }
            if (id >= ID_CD_BG_BASE && id < ID_CD_BG_BASE + 8) {
                SendMessageW(g_cd->hEdit, EM_REPLACESEL, TRUE, (LPARAM)BG_SWATCHES[id - ID_CD_BG_BASE].code);
                SetFocus(g_cd->hEdit);
                cd_refresh(g_cd);
                return 0;
            }
            if (id >= ID_CD_SYM_BASE && id < ID_CD_SYM_BASE + 16) {
                SendMessageW(g_cd->hEdit, EM_REPLACESEL, TRUE, (LPARAM)CD_SYMBOLS[id - ID_CD_SYM_BASE]);
                SetFocus(g_cd->hEdit);
                cd_refresh(g_cd);
                return 0;
            }
            if (id == ID_CD_STRIP) {
                wchar_t raw[512], clean[512];
                GetWindowTextW(g_cd->hEdit, raw, 512);
                strip_teos_colors(raw, clean, 512);
                SetWindowTextW(g_cd->hEdit, clean);
                SetFocus(g_cd->hEdit);
                cd_refresh(g_cd);
                return 0;
            }
            if (id == ID_CD_OK) {
                wchar_t buf[512];
                GetWindowTextW(g_cd->hEdit, buf, 512);
                BOOL used_def = FALSE;
                int wlen = (int)wcslen(buf);
                int blen = wlen > 0 ? WideCharToMultiByte(437, WC_NO_BEST_FIT_CHARS, buf, wlen, NULL, 0, NULL, &used_def) : 0;
                if (used_def || (wlen > 0 && blen <= 0)) {
                    MessageBoxW(hdlg, L"Contains a character that cannot be encoded in DOS CP437.", L"Color Editor", MB_ICONERROR);
                    return 0;
                }
                if (blen > g_cd->max_bytes) {
                    wchar_t m[128]; swprintf(m, 128, L"Text is %d bytes, max allowed for this field is %d bytes.", blen, g_cd->max_bytes);
                    MessageBoxW(hdlg, m, L"Color Editor", MB_ICONERROR);
                    return 0;
                }
                SetWindowTextW(g_cd->target_edit, buf);
                g_cd->accepted = 1;
                DestroyWindow(hdlg);
                return 0;
            }
            if (id == ID_CD_CANCEL) {
                DestroyWindow(hdlg);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hdlg);
            return 0;
        case WM_SIZE:
            layout_color_dlg(hdlg);
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO *mi = (MINMAXINFO *)lp;
            mi->ptMinTrackSize.x = 860;
            mi->ptMinTrackSize.y = 700;
            return 0;
        }
    }
    return DefWindowProcW(hdlg, msg, wp, lp);
}

static void open_color_editor(HWND target_edit, int max_bytes, const wchar_t *label) {
    if (!target_edit || !IsWindow(target_edit)) {
        MessageBoxW(g.hwnd, L"Click inside any name, description, ship model, or dialogue text box first, then click Color Editor.",
                    L"TEOS Color Editor", MB_ICONINFORMATION);
        return;
    }
    ColorDlgCtx ctx = {0};
    ctx.target_edit = target_edit;
    ctx.max_bytes = max_bytes > 0 ? max_bytes : 160;
    g_cd = &ctx;

    wchar_t title[128];
    swprintf(title, 128, L"Colors — %s", label ? label : L"Text");
    const int dlg_w = 980, dlg_h = 760;
    RECT owner;
    GetWindowRect(g.hwnd, &owner);
    int dlg_x = owner.left + ((owner.right - owner.left) - dlg_w) / 2;
    int dlg_y = owner.top + ((owner.bottom - owner.top) - dlg_h) / 2;
    if (dlg_x < 8) dlg_x = 8;
    if (dlg_y < 8) dlg_y = 8;
    HWND hdlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"TeosColorDlg", title,
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_VISIBLE,
                                dlg_x, dlg_y, dlg_w, dlg_h,
                                g.hwnd, NULL, GetModuleHandleW(NULL), NULL);
    teos_dwm_set_dark(hdlg, g_th.c.dark);

    ctx.hHint = make_ctrl(L"STATIC",
        L"These are the Turbo Pascal 7 colors planets.exe draws. Click a color to drop its code at the cursor. The black screen is what the player sees.",
        SS_LEFT, 0, 0, 0, 10, 10, hdlg, 0, g.font_ui);
    ctx.hPreview = CreateWindowExW(WS_EX_CLIENTEDGE, L"TeosPreview", L"", WS_CHILD | WS_VISIBLE,
                                   0, 0, 10, 10, hdlg, (HMENU)(INT_PTR)ID_CD_PREVIEW, GetModuleHandleW(NULL), NULL);
    ctx.hEdit = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP,
                          0, 0, 0, 10, 10, hdlg, ID_CD_EDIT, g.font_mono);
    ctx.hCounter = make_ctrl(L"STATIC", L"", SS_RIGHT, 0, 0, 0, 10, 10, hdlg, ID_CD_COUNTER, g.font_caption ? g.font_caption : g.font_ui);
    ctx.hFgLabel = make_ctrl(L"STATIC", L"Text color", SS_LEFT, 0, 0, 0, 10, 10, hdlg, 0, g.font_bold);
    for (int i = 0; i < 17; i++)
        ctx.hFg[i] = make_ctrl(L"BUTTON", FG_SWATCHES[i].name, BS_OWNERDRAW, 0, 0, 0, 10, 10, hdlg, ID_CD_FG_BASE + i, g.font_ui);
    ctx.hBlinkNote = make_ctrl(L"STATIC",
        L"Blink makes the following text flash. It is the only code that is not one of the 16 CRT colors.",
        SS_LEFT, 0, 0, 0, 10, 10, hdlg, 0, g.font_ui);
    ctx.hBgLabel = make_ctrl(L"STATIC", L"Background  —  eight CRT colors, black through light gray",
                             SS_LEFT, 0, 0, 0, 10, 10, hdlg, 0, g.font_bold);
    for (int i = 0; i < 8; i++)
        ctx.hBg[i] = make_ctrl(L"BUTTON", BG_SWATCHES[i].name, BS_OWNERDRAW, 0, 0, 0, 10, 10, hdlg, ID_CD_BG_BASE + i, g.font_ui);
    ctx.hSymLabel = make_ctrl(L"STATIC", L"Line symbols the game can show", SS_LEFT, 0, 0, 0, 10, 10, hdlg, 0, g.font_bold);
    for (int i = 0; i < 16; i++)
        ctx.hSym[i] = make_ctrl(L"BUTTON", CD_SYMBOLS[i], BS_PUSHBUTTON, 0, 0, 0, 10, 10, hdlg, ID_CD_SYM_BASE + i, g.font_mono);
    ctx.hStrip = make_ctrl(L"BUTTON", L"Remove color codes", BS_PUSHBUTTON, 0, 0, 0, 10, 10, hdlg, ID_CD_STRIP, g.font_ui);
    ctx.hOk = make_ctrl(L"BUTTON", L"Apply", BS_DEFPUSHBUTTON, 0, 0, 0, 10, 10, hdlg, ID_CD_OK, g.font_bold);
    ctx.hCancel = make_ctrl(L"BUTTON", L"Cancel", BS_PUSHBUTTON, 0, 0, 0, 10, 10, hdlg, ID_CD_CANCEL, g.font_ui);
    layout_color_dlg(hdlg);

    wchar_t initial[512];
    GetWindowTextW(target_edit, initial, 512);
    SetWindowTextW(ctx.hEdit, initial);
    cd_refresh(&ctx);
    SetFocus(ctx.hEdit);
    SendMessageW(ctx.hEdit, EM_SETSEL, (WPARAM)wcslen(initial), (LPARAM)wcslen(initial));

    EnableWindow(g.hwnd, FALSE);
    MSG msg;
    while (IsWindow(hdlg) && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(hdlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(g.hwnd, TRUE);
    SetForegroundWindow(g.hwnd);
    g_cd = NULL;
    if (ctx.accepted) {
        SetFocus(target_edit);
        set_status(L"Applied color-coded text to field.");
    }
}

/* ------------------------------------------------------------------------- */
/* DOS EXE Modern Hardware Patcher (TP7 CRT Error 200 & Read-Only Fix)       */
/* ------------------------------------------------------------------------- */

static int inspect_or_patch_tp7_exe(const wchar_t *exe_path, int apply_patch,
                                     int *needs_patch, wchar_t *report, size_t rep_cap) {
    *needs_patch = 0;
    size_t sz = 0;
    uint8_t *buf = read_entire_file(exe_path, &sz);
    if (!buf) {
        swprintf(report, rep_cap, L"Read failed");
        return 0;
    }

    int unpatched = 0, already_patched = 0;
    for (size_t i = 0; i + 12 <= sz; i++) {
        if (buf[i] == 0xB9 && buf[i+1] == 0x37 && buf[i+2] == 0x00) {
            if (buf[i+3] == 0xF7 && buf[i+4] == 0xF1) {
                unpatched++;
            } else if (buf[i+3] == 0x33 && buf[i+4] == 0xDB && buf[i+5] == 0x93 &&
                       buf[i+6] == 0x92 && buf[i+7] == 0xF7 && buf[i+8] == 0xF1 &&
                       buf[i+9] == 0x93 && buf[i+10] == 0xF7 && buf[i+11] == 0xF1) {
                already_patched++;
            }
        }
    }

    if (unpatched > 0) {
        int patchable = 0;
        for (size_t i = 2; i + 6 <= sz; i++) {
            if (buf[i] == 0xF7 && buf[i+1] == 0xD2 && buf[i+2] == 0xB9 &&
                buf[i+3] == 0x37 && buf[i+4] == 0x00 && buf[i+5] == 0xF7 && buf[i+6] == 0xF1) {
                if (apply_patch) buf[i] = 0x33; /* xor dx, dx -> prevents div cx overflow */
                patchable++;
            }
        }
        if (patchable > 0) {
            *needs_patch = 1;
            if (apply_patch) {
                wchar_t bak[128], err[256];
                if (save_atomic(exe_path, buf, sz, 1, bak, 128, err, 256)) {
                    swprintf(report, rep_cap, L"PATCHED (%d site, backup: %s)", patchable, bak);
                } else {
                    swprintf(report, rep_cap, L"Save error: %s", err);
                }
            } else {
                swprintf(report, rep_cap, L"NEEDS PATCH (%d unpatched TP7 CRT Delay site)", patchable);
            }
        } else {
            swprintf(report, rep_cap, L"Unpatched TP7 variant detected (manual review)");
        }
    } else if (already_patched > 0) {
        swprintf(report, rep_cap, L"OK (TP7 32-bit CRT Delay fix already present)");
    } else {
        swprintf(report, rep_cap, L"OK (No TP7 CRT Delay bug)");
    }
    free(buf);
    return 1;
}

static int is_editor_exe(const wchar_t *name) {
    return _wcsicmp(name, L"pteos_config.exe") == 0 || _wcsicmp(name, L"teos_editor.exe") == 0;
}

static void action_patch_dos_exes(void) {
    wchar_t pattern[MAX_PATH], summary[2048] = L"";
    swprintf(pattern, MAX_PATH, L"%s\\*.exe", g.data_dir);

    /* Phase 1: Dry-run scan of ALL *.exe and *.dat files */
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(pattern, &fd);
    int exe_count = 0, exe_need_patch = 0;
    swprintf(summary, 2048, L"Scanned folder: %s\n\nEXEs found:\n", g.data_dir);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (is_editor_exe(fd.cFileName)) continue;
            exe_count++;
            wchar_t full[MAX_PATH], rep[160];
            int needs = 0;
            swprintf(full, MAX_PATH, L"%s\\%s", g.data_dir, fd.cFileName);
            inspect_or_patch_tp7_exe(full, 0, &needs, rep, 160);
            if (needs) exe_need_patch++;
            if (wcslen(summary) + 220 < 2048) {
                wchar_t line[220];
                swprintf(line, 220, L"  • %s : %s\n", fd.cFileName, rep);
                wcscat(summary, line);
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }
    if (exe_count == 0) wcscat(summary, L"  (No *.exe files found)\n");

    int ro_dats = 0;
    swprintf(pattern, MAX_PATH, L"%s\\*.dat", g.data_dir);
    hFind = FindFirstFileW(pattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) ro_dats++;
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }

    wchar_t tail[320];
    swprintf(tail, 320, L"\nRead-Only *.dat files: %d\n", ro_dats);
    wcscat(summary, tail);

    if (exe_need_patch == 0 && ro_dats == 0) {
        wcscat(summary, L"\nNo patches or fixes are needed.");
        set_status(L"DOS EXE scan complete: no patches needed.");
        MessageBoxW(g.hwnd, summary, L"DOS Fix / Patch Scan", MB_ICONINFORMATION);
        return;
    }

    /* Phase 2: Ask user before modifying anything */
    wcscat(summary, L"\nApply patches/fixes now?\n(Automatic backups will be saved in backups\\ first.)");
    if (MessageBoxW(g.hwnd, summary, L"Confirm DOS Fix / Patch", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        set_status(L"DOS Fix / Patch cancelled by user (no files modified).");
        return;
    }

    /* Phase 3: Apply patches & clear Read-Only flags */
    wchar_t result[2048] = L"Applied DOS Fixes:\n\n";
    swprintf(pattern, MAX_PATH, L"%s\\*.exe", g.data_dir);
    hFind = FindFirstFileW(pattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (is_editor_exe(fd.cFileName)) continue;
            wchar_t full[MAX_PATH], rep[160];
            int needs = 0;
            swprintf(full, MAX_PATH, L"%s\\%s", g.data_dir, fd.cFileName);
            inspect_or_patch_tp7_exe(full, 1, &needs, rep, 160);
            if (needs && wcslen(result) + 220 < 2048) {
                wchar_t line[220];
                swprintf(line, 220, L"  • %s : %s\n", fd.cFileName, rep);
                wcscat(result, line);
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }

    int cleared = 0;
    swprintf(pattern, MAX_PATH, L"%s\\*.dat", g.data_dir);
    hFind = FindFirstFileW(pattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) {
                wchar_t full[MAX_PATH];
                swprintf(full, MAX_PATH, L"%s\\%s", g.data_dir, fd.cFileName);
                if (SetFileAttributesW(full, fd.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY)) cleared++;
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }

    swprintf(tail, 320, L"\nRead-Only flags cleared on *.dat files: %d", cleared);
    wcscat(result, tail);
    set_status(L"DOS Fix / Patch applied.");
    MessageBoxW(g.hwnd, result, L"DOS Fix / Patch Complete", MB_ICONINFORMATION);
}

/* ------------------------------------------------------------------------- */
/* Tab 0: Planets Binding                                                    */
/* ------------------------------------------------------------------------- */

static void refresh_planet_list(void) {
    SendMessageW(g.hPList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g.planet_count; i++) {
        wchar_t raw_nm[64], plain[64], line[128], tags[64] = L"";
        read_pstr_w(g.planets[i].raw, 0x0000, 50, raw_nm, 64);
        strip_teos_colors(raw_nm, plain, 64);
        if (g.planets[i].raw[0x0752]) wcscat(tags, L" [DEL]");
        if (g.planets[i].raw[0x04A7]) wcscat(tags, L" [Bank]");
        if (g.planets[i].raw[0x04A8]) wcscat(tags, L" [AllyHQ]");
        if (g.planets[i].raw[0x04A9]) wcscat(tags, L" [MarakHQ]");
        if (read_i16(g.planets[i].raw, 0x0777) == -2) wcscat(tags, L" [Indep]");
        swprintf(line, 128, L"#%02d %s%s", i + 1, plain, tags);
        SendMessageW(g.hPList, LB_ADDSTRING, 0, (LPARAM)line);
    }
    if (g.sel_planet >= 0 && g.sel_planet < g.planet_count)
        SendMessageW(g.hPList, LB_SETCURSEL, (WPARAM)g.sel_planet, 0);
}

static void load_planet_form(int idx) {
    if (idx < 0 || idx >= g.planet_count) return;
    g.suppress_notify = 1;
    g.sel_planet = idx;
    const PlanetRec *p = &g.planets[idx];
    wchar_t tmp[260], plain[64], hdr[128];

    read_pstr_w(p->raw, 0x0000, 50, tmp, 260); SetWindowTextW(g.hPName, tmp);
    strip_teos_colors(tmp, plain, 64);
    swprintf(hdr, 128, L"Planet #%d of %d — %s", idx + 1, g.planet_count, plain);
    SetWindowTextW(g.hPHeader, hdr);

    read_pstr_w(p->raw, 0x02C2, 40, tmp, 260);  SetWindowTextW(g.hPTcName, tmp);
    read_pstr_w(p->raw, 0x0364, 40, tmp, 260);  SetWindowTextW(g.hPTraderName, tmp);
    read_pstr_w(p->raw, 0x02EB, 120, tmp, 260); SetWindowTextW(g.hPTraderLooks, tmp);
    int fem = p->raw[0x074F] != 0;
    SendMessageW(g.hPGenderM, BM_SETCHECK, fem ? BST_UNCHECKED : BST_CHECKED, 0);
    SendMessageW(g.hPGenderF, BM_SETCHECK, fem ? BST_CHECKED : BST_UNCHECKED, 0);

    for (int i = 0; i < 5; i++) {
        read_pstr_w(p->raw, PLANET_DESC_BASE + i * PLANET_DESC_STRIDE, PLANET_DESC_MAX, tmp, 260);
        SetWindowTextW(g.hPDesc[i], tmp);
    }
    for (int i = 0; i < 2; i++) {
        read_pstr_w(p->raw, TC_DESC_BASE + i * TC_DESC_STRIDE, TC_DESC_MAX, tmp, 260);
        SetWindowTextW(g.hPTcDesc[i], tmp);
    }

    static const size_t fo[8] = { 0x04A7,0x04A8,0x04A9,0x04AA,0x04AB,0x0750,0x0751,0x0752 };
    for (int i = 0; i < 8; i++)
        SendMessageW(g.hPChk[i], BM_SETCHECK, p->raw[fo[i]] ? BST_CHECKED : BST_UNCHECKED, 0);

    int16_t own = read_i16(p->raw, 0x0777);
    SendMessageW(g.hPOwnAlly,   BM_SETCHECK, own == 0  ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hPOwnMarak,  BM_SETCHECK, own == -1 ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hPOwnIndep,  BM_SETCHECK, own == -2 ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hPOwnPlayer, BM_SETCHECK, own > 0   ? BST_CHECKED : BST_UNCHECKED, 0);
    teos_put_num(g.hPOwnNum, own > 0 ? own : 1, 0);
    EnableWindow(g.hPOwnNum, own > 0);

    teos_put_num(g.hPPop, read_i32(p->raw, 0x0779), 0);
    teos_put_num(g.hPArmy, read_i32(p->raw, 0x077D), 0);
    teos_put_num(g.hPGfx, read_i32(p->raw, 0x0781), 0);
    teos_put_num(g.hPIncome, read_i32(p->raw, 0x0789), 1);
    teos_put_num(g.hPTrades, read_i32(p->raw, 0x078D), 0);
    teos_put_num(g.hPUPwr, read_i16(p->raw, 0x04BB), 0);
    teos_put_num(g.hPUFire, read_i16(p->raw, 0x04BD), 0);

    refresh_rates_lv();
    update_planet_preview();
    g.suppress_notify = 0;
}

static void refresh_rates_lv(void) {
    ListView_DeleteAllItems(g.hPRatesLV);
    g.rate_row_count = 0;
    if (g.sel_planet < 0 || g.sel_planet >= g.planet_count) return;
    int show_all = (SendMessageW(g.hPRatesShowAll, BM_GETCHECK, 0, 0) == BST_CHECKED);
    const PlanetRec *p = &g.planets[g.sel_planet];
    for (int i = 0; i < GAME_ITEM_COUNT; i++) {
        if (!show_all && !g.items[i].is_used) continue;
        int row = g.rate_row_count++;
        g.rate_row_to_item[row] = i;
        wchar_t c0[16], c1[48], c2[32], c3[32], c4[32];
        swprintf(c0, 16, L"%d", i + 1);
        if (g.items[i].is_used) { wcsncpy(c1, g.items[i].name, 47); c1[47] = 0; teos_num_text(c2, 32, g.items[i].base_price, 1); }
        else { swprintf(c1, 48, L"(Unused #%d)", i + 1); wcscpy(c2, L"-"); }
        int16_t rate = read_i16(p->raw, TRADE_RATES_BASE + (size_t)i * 2);
        swprintf(c3, 32, L"%d%%", rate);
        if (!g.items[i].is_used) wcscpy(c4, L"-");
        else if (rate <= 0) wcscpy(c4, L"Not traded");
        else teos_num_text(c4, 32, ((long long)g.items[i].base_price * rate + 50) / 100, 1);
        LVITEMW lvi = {0}; lvi.mask = LVIF_TEXT; lvi.iItem = row; lvi.pszText = c0;
        ListView_InsertItem(g.hPRatesLV, &lvi);
        ListView_SetItemText(g.hPRatesLV, row, 1, c1);
        ListView_SetItemText(g.hPRatesLV, row, 2, c2);
        ListView_SetItemText(g.hPRatesLV, row, 3, c3);
        ListView_SetItemText(g.hPRatesLV, row, 4, c4);
    }
}

static int commit_planet_form(int show_ok) {
    if (g.sel_planet < 0 || g.sel_planet >= g.planet_count) return 1;
    PlanetRec st = g.planets[g.sel_planet];
    wchar_t buf[260], err[256]; int64_t v = 0;

    GetWindowTextW(g.hPName, buf, 260);        if (!write_pstr_w(st.raw, 0x0000, 50, buf, L"Planet Name", err, 256)) goto fail;
    GetWindowTextW(g.hPTcName, buf, 260);      if (!write_pstr_w(st.raw, 0x02C2, 40, buf, L"Trading Center Name", err, 256)) goto fail;
    GetWindowTextW(g.hPTraderName, buf, 260);  if (!write_pstr_w(st.raw, 0x0364, 40, buf, L"Trader's Name", err, 256)) goto fail;
    GetWindowTextW(g.hPTraderLooks, buf, 260); if (!write_pstr_w(st.raw, 0x02EB, 120, buf, L"Trader's Looks", err, 256)) goto fail;
    st.raw[0x074F] = (SendMessageW(g.hPGenderF, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;

    for (int i = 0; i < 5; i++) {
        wchar_t lbl[40]; swprintf(lbl, 40, L"Planet Desc Line %d", i + 1);
        GetWindowTextW(g.hPDesc[i], buf, 260);
        if (!write_pstr_w(st.raw, PLANET_DESC_BASE + i * PLANET_DESC_STRIDE, PLANET_DESC_MAX, buf, lbl, err, 256)) goto fail;
    }
    for (int i = 0; i < 2; i++) {
        wchar_t lbl[40]; swprintf(lbl, 40, L"TC Desc Line %d", i + 1);
        GetWindowTextW(g.hPTcDesc[i], buf, 260);
        if (!write_pstr_w(st.raw, TC_DESC_BASE + i * TC_DESC_STRIDE, TC_DESC_MAX, buf, lbl, err, 256)) goto fail;
    }
    static const size_t fo[8] = { 0x04A7,0x04A8,0x04A9,0x04AA,0x04AB,0x0750,0x0751,0x0752 };
    for (int i = 0; i < 8; i++) st.raw[fo[i]] = (SendMessageW(g.hPChk[i], BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;

    int16_t old_own = read_i16(st.raw, 0x0777), new_own = 0;
    if (SendMessageW(g.hPOwnMarak, BM_GETCHECK, 0, 0) == BST_CHECKED) new_own = -1;
    else if (SendMessageW(g.hPOwnIndep, BM_GETCHECK, 0, 0) == BST_CHECKED) new_own = -2;
    else if (SendMessageW(g.hPOwnPlayer, BM_GETCHECK, 0, 0) == BST_CHECKED) {
        GetWindowTextW(g.hPOwnNum, buf, 64);
        if (!parse_int_range(buf, 1, 32767, &v, L"Owner Player #", err, 256)) goto fail;
        new_own = (int16_t)v;
    }
    write_i16(st.raw, 0x0777, new_own);
    if (new_own != old_own && new_own <= 0) st.raw[0x0791] = 0;

    GetWindowTextW(g.hPPop, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Population", err, 256)) goto fail; write_i32(st.raw, 0x0779, (int32_t)v);
    GetWindowTextW(g.hPArmy, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Army", err, 256)) goto fail; write_i32(st.raw, 0x077D, (int32_t)v);
    GetWindowTextW(g.hPGfx, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"PLGRAPH Graphic #", err, 256)) goto fail; write_i32(st.raw, 0x0781, (int32_t)v);
    GetWindowTextW(g.hPIncome, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Gross Income", err, 256)) goto fail; write_i32(st.raw, 0x0789, (int32_t)v);
    GetWindowTextW(g.hPTrades, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Trades Today", err, 256)) goto fail; write_i32(st.raw, 0x078D, (int32_t)v);
    GetWindowTextW(g.hPUPwr, buf, 64);   if (!parse_int_range(buf, 0, 32767, &v, L"Utopian Power Units", err, 256)) goto fail; write_i16(st.raw, 0x04BB, (int16_t)v);
    GetWindowTextW(g.hPUFire, buf, 64);  if (!parse_int_range(buf, 0, 100, &v, L"Utopian Fire Level", err, 256)) goto fail; write_i16(st.raw, 0x04BD, (int16_t)v);

    if (memcmp(st.raw, g.planets[g.sel_planet].raw, PLANET_REC_SIZE) != 0) {
        g.planets[g.sel_planet] = st; g.planets_dirty = 1;
        refresh_planet_list(); update_tab_titles();
    }
    if (show_ok) set_status(L"Planet edits applied in memory.");
    return 1;
fail:
    MessageBoxW(g.hwnd, err, L"Validation Error (Planet)", MB_ICONERROR);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Tab 1: Ships Binding                                                      */
/* ------------------------------------------------------------------------- */

static void refresh_ship_list(void) {
    SendMessageW(g.hSList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g.ship_count; i++) {
        wchar_t raw_nm[64], plain[64], line[128];
        read_pstr_w(g.ships[i].raw, 0x1D, 30, raw_nm, 64);
        strip_teos_colors(raw_nm, plain, 64);
        int16_t av = read_i16(g.ships[i].raw, 0x0B);
        const wchar_t *tag = (av == 1) ? L" [Ally]" : ((av == 2) ? L" [Marak]" : L"");
        swprintf(line, 128, L"#%02d %s%s", i + 1, plain, tag);
        SendMessageW(g.hSList, LB_ADDSTRING, 0, (LPARAM)line);
    }
    if (g.sel_ship >= 0 && g.sel_ship < g.ship_count)
        SendMessageW(g.hSList, LB_SETCURSEL, (WPARAM)g.sel_ship, 0);
}

static void load_ship_form(int idx) {
    if (idx < 0 || idx >= g.ship_count) return;
    g.suppress_notify = 1;
    g.sel_ship = idx;
    const ShipRec *s = &g.ships[idx];
    wchar_t tmp[64], plain[64], hdr[128];

    read_pstr_w(s->raw, 0x1D, 30, tmp, 64); SetWindowTextW(g.hSModel, tmp);
    strip_teos_colors(tmp, plain, 64);
    swprintf(hdr, 128, L"Ship #%d of %d — %s", idx + 1, g.ship_count, plain);
    SetWindowTextW(g.hSHeader, hdr);

    read_pstr_w(s->raw, 0x3C, 8, tmp, 64); SetWindowTextW(g.hSLooks, tmp);
    read_pstr_w(s->raw, 0x55, 8, tmp, 64); SetWindowTextW(g.hSAnsi, tmp);
    int16_t av = read_i16(s->raw, 0x0B); if (av < 0 || av > 2) av = 0;
    SendMessageW(g.hSAvail, CB_SETCURSEL, (WPARAM)av, 0);

    teos_put_num(g.hSPrice, read_i32(s->raw, 0x51), 1);
    teos_put_num(g.hSOdds, read_i16(s->raw, 0x00), 0);
    teos_put_num(g.hSReactors, read_i32(s->raw, 0x5E), 0);
    teos_put_num(g.hSJumps, read_i32(s->raw, 0x7A), 0);
    teos_put_num(g.hSMaxF, read_i32(s->raw, 0x62), 0);
    teos_put_num(g.hSStartF, read_i32(s->raw, 0x72), 0);
    teos_put_num(g.hSMaxS, read_i32(s->raw, 0x6A), 0);
    teos_put_num(g.hSStartS, read_i32(s->raw, 0x76), 0);
    teos_put_num(g.hSTorps, read_i32(s->raw, 0x6E), 0);
    teos_put_num(g.hSMaxCargo, read_i32(s->raw, 0x66), 0);
    teos_put_num(g.hSBuyCargo, read_i32(s->raw, 0x8E), 0);

    update_ship_preview();
    g.suppress_notify = 0;
}

static int commit_ship_form(int show_ok) {
    if (g.sel_ship < 0 || g.sel_ship >= g.ship_count) return 1;
    ShipRec st = g.ships[g.sel_ship];
    wchar_t buf[128], err[256]; int64_t v = 0;

    GetWindowTextW(g.hSModel, buf, 128); if (!write_pstr_w(st.raw, 0x1D, 30, buf, L"Ship Model", err, 256)) goto fail;
    GetWindowTextW(g.hSLooks, buf, 128); if (!write_pstr_w(st.raw, 0x3C, 8, buf, L"Ship Looks Like", err, 256)) goto fail;
    GetWindowTextW(g.hSAnsi, buf, 128);  if (!write_pstr_w(st.raw, 0x55, 8, buf, L"ANSI File Name", err, 256)) goto fail;
    int av = (int)SendMessageW(g.hSAvail, CB_GETCURSEL, 0, 0); if (av < 0 || av > 2) av = 0;
    write_i16(st.raw, 0x0B, (int16_t)av);

    GetWindowTextW(g.hSPrice, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Price", err, 256)) goto fail; write_i32(st.raw, 0x51, (int32_t)v);
    GetWindowTextW(g.hSOdds, buf, 64);     if (!parse_int_range(buf, -32768, 32767, &v, L"Ship Odds", err, 256)) goto fail; write_i16(st.raw, 0x00, (int16_t)v);
    GetWindowTextW(g.hSReactors, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Reactors", err, 256)) goto fail; write_i32(st.raw, 0x5E, (int32_t)v);
    GetWindowTextW(g.hSJumps, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Jumps Per Day", err, 256)) goto fail; write_i32(st.raw, 0x7A, (int32_t)v);
    GetWindowTextW(g.hSMaxF, buf, 64);     if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Fighters", err, 256)) goto fail; write_i32(st.raw, 0x62, (int32_t)v);
    GetWindowTextW(g.hSStartF, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Startout Fighters", err, 256)) goto fail; write_i32(st.raw, 0x72, (int32_t)v);
    GetWindowTextW(g.hSMaxS, buf, 64);     if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Shields", err, 256)) goto fail; write_i32(st.raw, 0x6A, (int32_t)v);
    GetWindowTextW(g.hSStartS, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Startout Shields", err, 256)) goto fail; write_i32(st.raw, 0x76, (int32_t)v);
    GetWindowTextW(g.hSTorps, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Torpedoes", err, 256)) goto fail; write_i32(st.raw, 0x6E, (int32_t)v);
    GetWindowTextW(g.hSMaxCargo, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Cargo Spaces", err, 256)) goto fail; write_i32(st.raw, 0x66, (int32_t)v);
    GetWindowTextW(g.hSBuyCargo, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Cargo Bought With", err, 256)) goto fail; write_i32(st.raw, 0x8E, (int32_t)v);

    if (memcmp(st.raw, g.ships[g.sel_ship].raw, SHIP_REC_SIZE) != 0) {
        g.ships[g.sel_ship] = st; g.ships_dirty = 1;
        refresh_ship_list(); update_tab_titles();
    }
    if (show_ok) set_status(L"Ship edits applied in memory.");
    return 1;
fail:
    MessageBoxW(g.hwnd, err, L"Validation Error (Ship)", MB_ICONERROR);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Tab 2: NPCs (enemies.dat) Binding                                         */
/* ------------------------------------------------------------------------- */

static void refresh_enemy_list(void) {
    SendMessageW(g.hEList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g.enemy_count; i++) {
        wchar_t raw_nm[64], plain[64], line[128];
        read_pstr_w(g.enemies[i].raw, 0x0000, 30, raw_nm, 64);
        strip_teos_colors(raw_nm, plain, 64);
        uint8_t org = g.enemies[i].raw[0x03C3];
        const wchar_t *ot = (org == 1) ? L" [Ally]" : ((org == 2) ? L" [Marak]" : L"");
        swprintf(line, 128, L"#%02d %s%s", i + 1, plain, ot);
        SendMessageW(g.hEList, LB_ADDSTRING, 0, (LPARAM)line);
    }
    if (g.sel_enemy >= 0 && g.sel_enemy < g.enemy_count)
        SendMessageW(g.hEList, LB_SETCURSEL, (WPARAM)g.sel_enemy, 0);
}

static void load_enemy_form(int idx) {
    if (idx < 0 || idx >= g.enemy_count) return;
    g.suppress_notify = 1;
    g.sel_enemy = idx;
    const EnemyRec *e = &g.enemies[idx];
    wchar_t tmp[200], plain[64], hdr[128];

    read_pstr_w(e->raw, 0x0000, 30, tmp, 200); SetWindowTextW(g.hEName, tmp);
    strip_teos_colors(tmp, plain, 64);
    swprintf(hdr, 128, L"NPC #%d of %d — %s", idx + 1, g.enemy_count, plain);
    SetWindowTextW(g.hEHeader, hdr);

    read_pstr_w(e->raw, 0x001F, 30, tmp, 200); SetWindowTextW(g.hEShipName, tmp);
    read_pstr_w(e->raw, 0x04D1, 30, tmp, 200); SetWindowTextW(g.hEModel, tmp);
    uint8_t org = e->raw[0x03C3]; if (org > 2) org = 0;
    SendMessageW(g.hEOrg, CB_SETCURSEL, (WPARAM)org, 0);

    int fem = e->raw[0x04B4] != 0;
    SendMessageW(g.hEGenderM, BM_SETCHECK, fem ? BST_UNCHECKED : BST_CHECKED, 0);
    SendMessageW(g.hEGenderF, BM_SETCHECK, fem ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hEBlown, BM_SETCHECK, e->raw[0x04B5] ? BST_CHECKED : BST_UNCHECKED, 0);

    teos_put_num(g.hEExp, read_i32(e->raw, 0x03B3), 0);
    teos_put_num(g.hEBucks, read_i32(e->raw, 0x03BF), 1);
    teos_put_num(g.hEFight, read_i32(e->raw, 0x03B7), 0);
    teos_put_num(g.hEMaxF, read_i32(e->raw, 0x0509), 0);
    teos_put_num(g.hEShield, read_i32(e->raw, 0x03C4), 0);
    teos_put_num(g.hEMaxS, read_i32(e->raw, 0x0511), 0);
    teos_put_num(g.hEHolds, read_i32(e->raw, 0x050D), 0);
    teos_put_num(g.hEReact, read_i32(e->raw, 0x0505), 0);
    teos_put_num(g.hETorps, read_i32(e->raw, 0x0515), 0);
    teos_put_num(g.hEJumps, read_i32(e->raw, 0x0519), 0);
    teos_put_num(g.hEOdds, read_i16(e->raw, 0x04CF), 0);
    teos_put_num(g.hEIntel, read_i32(e->raw, 0x049C), 0);
    teos_put_num(g.hEAtt, read_i32(e->raw, 0x0498), 0);
    teos_put_num(g.hEGift, read_i16(e->raw, 0x04BD), 0);

    static const size_t toffs[5] = { 0x003E, 0x00DF, 0x01D0, 0x0271, 0x0312 };
    for (int i = 0; i < 5; i++) {
        read_pstr_w(e->raw, toffs[i], 160, tmp, 200);
        SetWindowTextW(g.hETxt[i], tmp);
    }
    update_enemy_preview();
    g.suppress_notify = 0;
}

static int commit_enemy_form(int show_ok) {
    if (g.sel_enemy < 0 || g.sel_enemy >= g.enemy_count) return 1;
    EnemyRec st = g.enemies[g.sel_enemy];
    wchar_t buf[200], err[256]; int64_t v = 0;

    GetWindowTextW(g.hEName, buf, 200);     if (!write_pstr_w(st.raw, 0x0000, 30, buf, L"NPC Name", err, 256)) goto fail;
    GetWindowTextW(g.hEShipName, buf, 200); if (!write_pstr_w(st.raw, 0x001F, 30, buf, L"NPC Ship Name", err, 256)) goto fail;
    GetWindowTextW(g.hEModel, buf, 200);    if (!write_pstr_w(st.raw, 0x04D1, 30, buf, L"NPC Ship Model", err, 256)) goto fail;

    int org = (int)SendMessageW(g.hEOrg, CB_GETCURSEL, 0, 0); if (org < 0 || org > 2) org = 0;
    st.raw[0x03C3] = (uint8_t)org;
    st.raw[0x04B4] = (SendMessageW(g.hEGenderF, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    st.raw[0x04B5] = (SendMessageW(g.hEBlown, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;

    GetWindowTextW(g.hEExp, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Experience", err, 256)) goto fail; write_i32(st.raw, 0x03B3, (int32_t)v);
    GetWindowTextW(g.hEBucks, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Space Bucks", err, 256)) goto fail; write_i32(st.raw, 0x03BF, (int32_t)v);
    GetWindowTextW(g.hEFight, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Fighters", err, 256)) goto fail; write_i32(st.raw, 0x03B7, (int32_t)v);
    GetWindowTextW(g.hEMaxF, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Fighters", err, 256)) goto fail; write_i32(st.raw, 0x0509, (int32_t)v);
    GetWindowTextW(g.hEShield, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Shields", err, 256)) goto fail; write_i32(st.raw, 0x03C4, (int32_t)v);
    GetWindowTextW(g.hEMaxS, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Shields", err, 256)) goto fail; write_i32(st.raw, 0x0511, (int32_t)v);
    GetWindowTextW(g.hEHolds, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Holds", err, 256)) goto fail; write_i32(st.raw, 0x050D, (int32_t)v);
    GetWindowTextW(g.hEReact, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Reactors", err, 256)) goto fail; write_i32(st.raw, 0x0505, (int32_t)v);
    GetWindowTextW(g.hETorps, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Torpedoes", err, 256)) goto fail; write_i32(st.raw, 0x0515, (int32_t)v);
    GetWindowTextW(g.hEJumps, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Jumps Per Day", err, 256)) goto fail; write_i32(st.raw, 0x0519, (int32_t)v);
    GetWindowTextW(g.hEOdds, buf, 64);   if (!parse_int_range(buf, -32768, 32767, &v, L"Ship Odds", err, 256)) goto fail; write_i16(st.raw, 0x04CF, (int16_t)v);
    GetWindowTextW(g.hEIntel, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Intelligence", err, 256)) goto fail; write_i32(st.raw, 0x049C, (int32_t)v);
    GetWindowTextW(g.hEAtt, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Attitude", err, 256)) goto fail; write_i32(st.raw, 0x0498, (int32_t)v);
    GetWindowTextW(g.hEGift, buf, 64);   if (!parse_int_range(buf, 0, 40, &v, L"Gift Preference (0..40)", err, 256)) goto fail; write_i16(st.raw, 0x04BD, (int16_t)v);

    static const size_t toffs[5] = { 0x003E, 0x00DF, 0x01D0, 0x0271, 0x0312 };
    static const wchar_t *tlbls[5] = { L"Boast", L"Friend", L"UnderFire", L"Run", L"Running" };
    for (int i = 0; i < 5; i++) {
        GetWindowTextW(g.hETxt[i], buf, 200);
        if (!write_pstr_w(st.raw, toffs[i], 160, buf, tlbls[i], err, 256)) goto fail;
    }

    if (memcmp(st.raw, g.enemies[g.sel_enemy].raw, ENEMY_REC_SIZE) != 0) {
        g.enemies[g.sel_enemy] = st; g.enemies_dirty = 1;
        refresh_enemy_list(); update_tab_titles();
    }
    if (show_ok) set_status(L"NPC edits applied in memory.");
    return 1;
fail:
    MessageBoxW(g.hwnd, err, L"Validation Error (NPC)", MB_ICONERROR);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Tab 3: Players (trader.dat) Binding                                       */
/* ------------------------------------------------------------------------- */

static void refresh_trader_list(void) {
    SendMessageW(g.hTList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g.trader_count; i++) {
        wchar_t raw_nm[64], plain[64], line[128];
        read_pstr_w(g.traders[i].raw, 0x0000, 25, raw_nm, 64);
        strip_teos_colors(raw_nm, plain, 64);
        const wchar_t *del = g.traders[i].raw[0x02A1] ? L" [DEL]" : L"";
        swprintf(line, 128, L"#%02d %s%s", i + 1, plain, del);
        SendMessageW(g.hTList, LB_ADDSTRING, 0, (LPARAM)line);
    }
    if (g.sel_trader >= 0 && g.sel_trader < g.trader_count)
        SendMessageW(g.hTList, LB_SETCURSEL, (WPARAM)g.sel_trader, 0);
}

static void refresh_trader_cargo_lv(void) {
    ListView_DeleteAllItems(g.hTCargoLV);
    if (g.sel_trader < 0 || g.sel_trader >= g.trader_count) return;
    const TraderRec *t = &g.traders[g.sel_trader];
    for (int i = 0; i < GAME_ITEM_COUNT; i++) {
        wchar_t c0[16], c1[48], c2[32];
        swprintf(c0, 16, L"%d", i + 1);
        if (g.items[i].is_used) { wcsncpy(c1, g.items[i].name, 47); c1[47] = 0; }
        else swprintf(c1, 48, L"(Unused #%d)", i + 1);
        int16_t qty = read_i16(t->raw, 0x01F7 + (size_t)i * 2);
        teos_num_text(c2, 32, qty, 0);
        LVITEMW lvi = {0}; lvi.mask = LVIF_TEXT; lvi.iItem = i; lvi.pszText = c0;
        ListView_InsertItem(g.hTCargoLV, &lvi);
        ListView_SetItemText(g.hTCargoLV, i, 1, c1);
        ListView_SetItemText(g.hTCargoLV, i, 2, c2);
    }
}

static void load_trader_form(int idx) {
    if (idx < 0 || idx >= g.trader_count) return;
    g.suppress_notify = 1;
    g.sel_trader = idx;
    const TraderRec *t = &g.traders[idx];
    wchar_t tmp[64], plain[64], hdr[128];

    read_pstr_w(t->raw, 0x0000, 25, tmp, 64); SetWindowTextW(g.hTName, tmp);
    strip_teos_colors(tmp, plain, 64);
    swprintf(hdr, 128, L"Player #%d of %d — %s", idx + 1, g.trader_count, plain);
    SetWindowTextW(g.hTHeader, hdr);

    read_pstr_w(t->raw, 0x001A, 25, tmp, 64); SetWindowTextW(g.hTRealName, tmp);
    uint8_t org = t->raw[0x0299]; if (org > 2) org = 0;
    SendMessageW(g.hTOrg, CB_SETCURSEL, (WPARAM)org, 0);

    int fem = t->raw[0x01A7] != 0;
    SendMessageW(g.hTGenderM, BM_SETCHECK, fem ? BST_UNCHECKED : BST_CHECKED, 0);
    SendMessageW(g.hTGenderF, BM_SETCHECK, fem ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hTCloak, BM_SETCHECK, t->raw[0x01A6] ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hTBlown, BM_SETCHECK, t->raw[0x029B] ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g.hTDel,   BM_SETCHECK, t->raw[0x02A1] ? BST_CHECKED : BST_UNCHECKED, 0);

    teos_put_num(g.hTPlanet, read_i32(t->raw, 0x018A), 0);
    teos_put_num(g.hTExp, read_i32(t->raw, 0x01B0), 0);
    teos_put_num(g.hTBucks, read_i32(t->raw, 0x01A8), 1);
    teos_put_num(g.hTBank, read_i32(t->raw, 0x01AC), 1);
    teos_put_num(g.hTHyper, read_i32(t->raw, 0x019A), 0);
    teos_put_num(g.hTFight, read_i32(t->raw, 0x018E), 0);
    teos_put_num(g.hTShield, read_i32(t->raw, 0x0186), 0);
    teos_put_num(g.hTAKills, read_i32(t->raw, 0x0285), 0);
    teos_put_num(g.hTMKills, read_i32(t->raw, 0x0289), 0);
    teos_put_num(g.hTNKills, read_i32(t->raw, 0x028D), 0);

    read_pstr_w(t->raw, 0x0034, 25, tmp, 64); SetWindowTextW(g.hTShipName, tmp);
    read_pstr_w(t->raw, 0x01D0, 30, tmp, 64); SetWindowTextW(g.hTModel, tmp);
    read_pstr_w(t->raw, 0x027C,  8, tmp, 64); SetWindowTextW(g.hTSym, tmp);
    teos_put_num(g.hTOdds, read_i16(t->raw, 0x01CE), 0);
    teos_put_num(g.hTMaxF, read_i32(t->raw, 0x01EF), 0);
    teos_put_num(g.hTMaxS, read_i32(t->raw, 0x0278), 0);
    teos_put_num(g.hTMaxH, read_i32(t->raw, 0x01F3), 0);
    teos_put_num(g.hTMaxR, read_i32(t->raw, 0x0291), 0);
    teos_put_num(g.hTMaxT, read_i32(t->raw, 0x0295), 0);
    teos_put_num(g.hTJumps, read_i32(t->raw, 0x0274), 0);

    refresh_trader_cargo_lv();
    g.suppress_notify = 0;
}

static int commit_trader_form(int show_ok) {
    if (g.sel_trader < 0 || g.sel_trader >= g.trader_count) return 1;
    TraderRec st = g.traders[g.sel_trader];
    wchar_t buf[128], err[256]; int64_t v = 0;

    GetWindowTextW(g.hTName, buf, 128);     if (!write_pstr_w(st.raw, 0x0000, 25, buf, L"Player Name", err, 256)) goto fail;
    GetWindowTextW(g.hTRealName, buf, 128); if (!write_pstr_w(st.raw, 0x001A, 25, buf, L"Real Name", err, 256)) goto fail;
    GetWindowTextW(g.hTShipName, buf, 128); if (!write_pstr_w(st.raw, 0x0034, 25, buf, L"Ship Name", err, 256)) goto fail;
    GetWindowTextW(g.hTModel, buf, 128);    if (!write_pstr_w(st.raw, 0x01D0, 30, buf, L"Ship Model", err, 256)) goto fail;
    GetWindowTextW(g.hTSym, buf, 128);      if (!write_pstr_w(st.raw, 0x027C,  8, buf, L"Ship Symbol", err, 256)) goto fail;

    int org = (int)SendMessageW(g.hTOrg, CB_GETCURSEL, 0, 0); if (org < 0 || org > 2) org = 0;
    st.raw[0x0299] = (uint8_t)org;
    st.raw[0x01A7] = (SendMessageW(g.hTGenderF, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    st.raw[0x01A6] = (SendMessageW(g.hTCloak, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    st.raw[0x029B] = (SendMessageW(g.hTBlown, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    st.raw[0x02A1] = (SendMessageW(g.hTDel,   BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;

    GetWindowTextW(g.hTPlanet, buf, 64); if (!parse_int_range(buf, 1, 2147483647LL, &v, L"Current Planet", err, 256)) goto fail; write_i32(st.raw, 0x018A, (int32_t)v);
    GetWindowTextW(g.hTExp, buf, 64);    if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Experience", err, 256)) goto fail; write_i32(st.raw, 0x01B0, (int32_t)v);
    GetWindowTextW(g.hTBucks, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Space Bucks", err, 256)) goto fail; write_i32(st.raw, 0x01A8, (int32_t)v);
    GetWindowTextW(g.hTBank, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Bank Bucks", err, 256)) goto fail; write_i32(st.raw, 0x01AC, (int32_t)v);
    GetWindowTextW(g.hTHyper, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Hyper Power", err, 256)) goto fail; write_i32(st.raw, 0x019A, (int32_t)v);
    GetWindowTextW(g.hTFight, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Fighters", err, 256)) goto fail; write_i32(st.raw, 0x018E, (int32_t)v);
    GetWindowTextW(g.hTShield, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Shields", err, 256)) goto fail; write_i32(st.raw, 0x0186, (int32_t)v);
    GetWindowTextW(g.hTAKills, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Alliance Kills", err, 256)) goto fail; write_i32(st.raw, 0x0285, (int32_t)v);
    GetWindowTextW(g.hTMKills, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Maraken Kills", err, 256)) goto fail; write_i32(st.raw, 0x0289, (int32_t)v);
    GetWindowTextW(g.hTNKills, buf, 64); if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Neutral Kills", err, 256)) goto fail; write_i32(st.raw, 0x028D, (int32_t)v);
    GetWindowTextW(g.hTOdds, buf, 64);   if (!parse_int_range(buf, -32768, 32767, &v, L"Ship Odds", err, 256)) goto fail; write_i16(st.raw, 0x01CE, (int16_t)v);
    GetWindowTextW(g.hTMaxF, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Fighters", err, 256)) goto fail; write_i32(st.raw, 0x01EF, (int32_t)v);
    GetWindowTextW(g.hTMaxS, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Shields", err, 256)) goto fail; write_i32(st.raw, 0x0278, (int32_t)v);
    GetWindowTextW(g.hTMaxH, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Holds", err, 256)) goto fail; write_i32(st.raw, 0x01F3, (int32_t)v);
    GetWindowTextW(g.hTMaxR, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Reactors", err, 256)) goto fail; write_i32(st.raw, 0x0291, (int32_t)v);
    GetWindowTextW(g.hTMaxT, buf, 64);   if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Max Torpedoes", err, 256)) goto fail; write_i32(st.raw, 0x0295, (int32_t)v);
    GetWindowTextW(g.hTJumps, buf, 64);  if (!parse_int_range(buf, 0, 2147483647LL, &v, L"Jumps Per Day", err, 256)) goto fail; write_i32(st.raw, 0x0274, (int32_t)v);

    if (memcmp(st.raw, g.traders[g.sel_trader].raw, TRADER_REC_SIZE) != 0) {
        g.traders[g.sel_trader] = st; g.traders_dirty = 1;
        refresh_trader_list(); update_tab_titles();
    }
    if (show_ok) set_status(L"Player edits applied in memory.");
    return 1;
fail:
    MessageBoxW(g.hwnd, err, L"Validation Error (Player)", MB_ICONERROR);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Tab 4: Items (game.dat) Binding                                           */
/* ------------------------------------------------------------------------- */

static void refresh_items_lv(void) {
    ListView_DeleteAllItems(g.hILV);
    for (int i = 0; i < GAME_ITEM_COUNT; i++) {
        wchar_t c0[16], c1[48], c2[32], c3[32];
        swprintf(c0, 16, L"%d", i + 1);
        if (g.items[i].is_used) { wcsncpy(c1, g.items[i].name, 47); c1[47] = 0; }
        else swprintf(c1, 48, L"(Unused #%d)", i + 1);
        teos_num_text(c2, 32, g.items[i].base_price, 1);
        if (g.items[i].max_hold == 0) wcscpy(c3, L"0 (No Max)");
        else teos_num_text(c3, 32, g.items[i].max_hold, 0);
        LVITEMW lvi = {0}; lvi.mask = LVIF_TEXT; lvi.iItem = i; lvi.pszText = c0;
        ListView_InsertItem(g.hILV, &lvi);
        ListView_SetItemText(g.hILV, i, 1, c1);
        ListView_SetItemText(g.hILV, i, 2, c2);
        ListView_SetItemText(g.hILV, i, 3, c3);
    }
}

static void load_item_form(int idx) {
    if (idx < 0 || idx >= GAME_ITEM_COUNT) return;
    g.sel_item = idx;
    wchar_t lbl[64];
    swprintf(lbl, 64, L"Editing Item Slot #%d (game.dat):", idx + 1);
    SetWindowTextW(g.hILbl, lbl);
    SetWindowTextW(g.hIName, g.items[idx].name);
    teos_put_num(g.hIPrice, g.items[idx].base_price, 1);
    teos_put_num(g.hIMax, g.items[idx].max_hold, 0);
}

static int commit_item_form(int clear_slot, int show_ok) {
    if (!g.has_game) {
        if (show_ok) MessageBoxW(g.hwnd, L"game.dat is not loaded.", L"Items", MB_ICONINFORMATION);
        return 1;
    }
    int idx = g.sel_item;
    if (idx < 0 || idx >= GAME_ITEM_COUNT) return 1;
    size_t pos = GAME_ITEM_OFFSET + (size_t)idx * GAME_ITEM_STRIDE;
    GameRec st = g.game;
    wchar_t buf[64], err[256]; int64_t pr = 0, mx = 0;

    if (clear_slot) {
        write_pstr_w(st.raw, pos, 25, L"", L"Item Name", err, 256);
        write_i32(st.raw, pos + 26, 0);
        write_i32(st.raw, pos + 30, 0);
    } else {
        GetWindowTextW(g.hIName, buf, 64);
        if (!write_pstr_w(st.raw, pos, 25, buf, L"Item Name", err, 256)) goto fail;
        GetWindowTextW(g.hIPrice, buf, 64);
        if (!parse_int_range(buf, 0, 2147483647LL, &pr, L"Base Price", err, 256)) goto fail;
        GetWindowTextW(g.hIMax, buf, 64);
        if (!parse_int_range(buf, 0, 2147483647LL, &mx, L"Max Holdable", err, 256)) goto fail;
        write_i32(st.raw, pos + 26, (int32_t)pr);
        write_i32(st.raw, pos + 30, (int32_t)mx);
    }
    if (memcmp(st.raw, g.game.raw, GAME_REC_SIZE) != 0) {
        g.game = st;
        g.game_dirty = 1;
        extract_game_items(&g.game, 1, g.items);
        refresh_items_lv();
        refresh_rates_lv();
        refresh_trader_cargo_lv();
        update_tab_titles();
    }
    if (show_ok) set_status(L"Updated item in game.dat (in memory; click Save Current/All to write).");
    return 1;
fail:
    if (show_ok) MessageBoxW(g.hwnd, err, L"Validation Error (Item)", MB_ICONERROR);
    return 0;
}

static void action_update_item(int clear_slot) {
    if (!commit_item_form(clear_slot, 1)) return;
    load_item_form(g.sel_item);
}

static const struct {
    size_t off;
    const wchar_t *label;
    int64_t min_v;
    int64_t max_v;
} GAME_CFG_FIELDS[GAME_HDR_I32_COUNT] = {
    { 0x00, L"Max anticloak level (1-1000)",          0,    1000 },
    { 0x04, L"Planet fighting odds",                0, 2147483647LL },
    { 0x08, L"Delete inactive players after (days)", 0, 2147483647LL },
    { 0x0C, L"Max commodity slots (typically 40)",    0,      40 },
    { 0x10, L"Unmapped config (0x10) — experts",    0, 2147483647LL },
    { 0x14, L"Max fighter/shield price changes/day",0, 2147483647LL },
    { 0x18, L"Max planet graffiti lines",           0, 2147483647LL },
    { 0x1C, L"Reserved (0x1C)",                     0, 2147483647LL },
    { 0x20, L"Last maintenance date (packed int)",  0, 2147483647LL },
    { 0x24, L"Unmapped config (0x24) — experts",    0, 2147483647LL },
    { 0x28, L"Max fighter & shield price",          0, 2147483647LL },
    { 0x2C, L"Reserved (0x2C)",                     0, 2147483647LL },
};

static void load_game_config_form(void) {
    if (!g.has_game) return;
    g.suppress_notify = 1;
    wchar_t tmp[64];
    for (int i = 0; i < GAME_HDR_I32_COUNT; i++) {
        teos_put_num(g.hGCfgNum[i], read_i32(g.game.raw, GAME_CFG_FIELDS[i].off), i == 10);
    }
    read_cstr_w(g.game.raw, GAME_OFF_SCORE_ANS, GAME_SCORE_ANS_CAP, tmp, 64);
    SetWindowTextW(g.hGCfgAnsi, tmp);
    read_pstr_w(g.game.raw, GAME_OFF_SCORE_ASC, GAME_SCORE_ASC_MAX, tmp, 64);
    SetWindowTextW(g.hGCfgAscii, tmp);
    read_pstr_w(g.game.raw, GAME_OFF_BBS_NAME, GAME_BBS_NAME_MAX, tmp, 64);
    SetWindowTextW(g.hGCfgBbs, tmp);
    read_pstr_w(g.game.raw, GAME_OFF_SYSOP_NAME, GAME_SYSOP_NAME_MAX, tmp, 64);
    SetWindowTextW(g.hGCfgSysop, tmp);
    g.suppress_notify = 0;
}

static int commit_game_config_form(int show_ok) {
    if (!g.has_game) return 1;
    GameRec st = g.game;
    wchar_t buf[128], err[256];
    int64_t v = 0;
    for (int i = 0; i < GAME_HDR_I32_COUNT; i++) {
        GetWindowTextW(g.hGCfgNum[i], buf, 64);
        if (!parse_int_range(buf, GAME_CFG_FIELDS[i].min_v, GAME_CFG_FIELDS[i].max_v, &v,
                             GAME_CFG_FIELDS[i].label, err, 256)) goto fail;
        write_i32(st.raw, GAME_CFG_FIELDS[i].off, (int32_t)v);
    }
    GetWindowTextW(g.hGCfgAnsi, buf, 128);
    if (!write_cstr_w(st.raw, GAME_OFF_SCORE_ANS, GAME_SCORE_ANS_CAP, buf, L"ANSI score path", err, 256)) goto fail;
    GetWindowTextW(g.hGCfgAscii, buf, 128);
    if (!write_pstr_w(st.raw, GAME_OFF_SCORE_ASC, GAME_SCORE_ASC_MAX, buf, L"ASCII score path", err, 256)) goto fail;
    GetWindowTextW(g.hGCfgBbs, buf, 128);
    if (!write_pstr_w(st.raw, GAME_OFF_BBS_NAME, GAME_BBS_NAME_MAX, buf, L"BBS name", err, 256)) goto fail;
    GetWindowTextW(g.hGCfgSysop, buf, 128);
    if (!write_pstr_w(st.raw, GAME_OFF_SYSOP_NAME, GAME_SYSOP_NAME_MAX, buf, L"Sysop name", err, 256)) goto fail;

    if (memcmp(st.raw, g.game.raw, GAME_REC_SIZE) != 0) {
        g.game = st;
        g.game_dirty = 1;
        update_tab_titles();
    }
    if (show_ok) set_status(L"Game config applied in memory (Save Tab to write game.dat).");
    return 1;
fail:
    if (show_ok) MessageBoxW(g.hwnd, err, L"Validation Error (Game Config)", MB_ICONERROR);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Save & Bulk Actions                                                       */
/* ------------------------------------------------------------------------- */

static int save_file_by_tab(int tab) {
    wchar_t bak[128] = L"", err[256] = L"", msg[320];
    if (tab == 0) {
        if (!g.has_planets || !commit_planet_form(0)) return 0;
        if (!save_atomic(g.planets_path, g.planets, (size_t)g.planet_count * PLANET_REC_SIZE, 1, bak, 128, err, 256)) goto fail;
        g.planets_dirty = 0; swprintf(msg, 320, L"Saved planets.dat (backup: %s)", bak);
    } else if (tab == 1) {
        if (!g.has_ships || !commit_ship_form(0)) return 0;
        if (!save_atomic(g.ships_path, g.ships, (size_t)g.ship_count * SHIP_REC_SIZE, 1, bak, 128, err, 256)) goto fail;
        g.ships_dirty = 0; swprintf(msg, 320, L"Saved ship.dat (backup: %s)", bak);
    } else if (tab == 2) {
        if (!g.has_enemies || !commit_enemy_form(0)) return 0;
        if (!save_atomic(g.enemies_path, g.enemies, (size_t)g.enemy_count * ENEMY_REC_SIZE, 1, bak, 128, err, 256)) goto fail;
        g.enemies_dirty = 0; swprintf(msg, 320, L"Saved enemies.dat (backup: %s)", bak);
    } else if (tab == 3) {
        if (!g.has_traders || !commit_trader_form(0)) return 0;
        if (!save_atomic(g.traders_path, g.traders, (size_t)g.trader_count * TRADER_REC_SIZE, 1, bak, 128, err, 256)) goto fail;
        g.traders_dirty = 0; swprintf(msg, 320, L"Saved trader.dat (backup: %s)", bak);
    } else if (tab == 4) {
        if (!g.has_game || !commit_game_config_form(0) || !commit_item_form(0, 0)) return 0;
        if (!save_atomic(g.game_path, g.game.raw, GAME_REC_SIZE, 1, bak, 128, err, 256)) goto fail;
        g.game_dirty = 0; swprintf(msg, 320, L"Saved game.dat (backup: %s)", bak);
    } else if (tab == 5) {
        wchar_t buf[64]; int64_t v = 0;
        GetWindowTextW(g.hTmDay, buf, 64);
        if (!parse_int_range(buf, 0, 999999, &v, L"Game Day", err, 256)) goto fail;
        if (!save_time_dat(g.time_path, (int32_t)v, bak, 128, err, 256)) goto fail;
        g.game_day = (int32_t)v; g.time_dirty = 0; g.has_time = 1;
        swprintf(msg, 320, L"Saved time.dat = Day %d (backup: %s)", (int)v, bak);
    } else {
        return 0;
    }
    update_tab_titles();
    set_status(msg);
    return 1;
fail:
    if (err[0]) MessageBoxW(g.hwnd, err, L"Save Error", MB_ICONERROR);
    return 0;
}

static void action_save_all(void) {
    if (g.has_planets && g.planets_dirty && !save_file_by_tab(0)) return;
    if (g.has_ships   && g.ships_dirty   && !save_file_by_tab(1)) return;
    if (g.has_enemies && g.enemies_dirty && !save_file_by_tab(2)) return;
    if (g.has_traders && g.traders_dirty && !save_file_by_tab(3)) return;
    if (g.has_game    && g.game_dirty    && !save_file_by_tab(4)) return;
    if (g.time_dirty  && !save_file_by_tab(5)) return;
    set_status(L"All modified files saved with automatic backups in backups\\.");
}

static void action_backup_now(void) {
    const wchar_t *paths[6] = {
        g.planets_path, g.ships_path, g.enemies_path, g.traders_path,
        g.game_path, g.time_path
    };
    int n = 0; wchar_t b[128];
    for (int i = 0; i < 6; i++) {
        if (create_backup_file(paths[i], b, 128)) n++;
    }
    wchar_t msg[128];
    swprintf(msg, 128, L"Created %d timestamped backup(s) in backups\\.", n);
    set_status(msg);
    MessageBoxW(g.hwnd, msg, L"Backup Created", MB_ICONINFORMATION);
}

static void action_set_nonhq_independent(void) {
    if (!g.has_planets || g.planet_count == 0 || !commit_planet_form(0)) return;
    int non_hq = 0, hq = 0;
    for (int i = 0; i < g.planet_count; i++) {
        if (g.planets[i].raw[0x04A8] || g.planets[i].raw[0x04A9]) hq++; else non_hq++;
    }
    wchar_t q[320];
    swprintf(q, 320, L"Set %d non-headquarters planet(s) to Independent / Unowned (owner = -2)?\n\n"
                     L"%d HQ planet(s) (Alliance/Maraken Base) will remain unchanged.", non_hq, hq);
    if (MessageBoxW(g.hwnd, q, L"Set Non-HQ Planets Independent", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    int ch = 0;
    for (int i = 0; i < g.planet_count; i++) {
        if (!g.planets[i].raw[0x04A8] && !g.planets[i].raw[0x04A9]) {
            write_i16(g.planets[i].raw, 0x0777, -2);
            g.planets[i].raw[0x0791] = 0;
            ch++;
        }
    }
    if (ch) { g.planets_dirty = 1; refresh_planet_list(); load_planet_form(g.sel_planet); update_tab_titles(); }
    set_status(L"Set all non-HQ planets to Independent (-2).");
}

static void action_set_all_ships_avail(int16_t av, const wchar_t *lbl) {
    if (!g.has_ships || g.ship_count == 0 || !commit_ship_form(0)) return;
    wchar_t q[256];
    swprintf(q, 256, L"Set ALL %d ship(s) in ship.dat to:\n  %s?", g.ship_count, lbl);
    if (MessageBoxW(g.hwnd, q, L"Bulk Ship Availability", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    for (int i = 0; i < g.ship_count; i++) write_i16(g.ships[i].raw, 0x0B, av);
    g.ships_dirty = 1; refresh_ship_list(); load_ship_form(g.sel_ship); update_tab_titles();
    set_status(L"Updated faction availability on all ships.");
}

/* ------------------------------------------------------------------------- */
/* Window Construction                                                       */
/* ------------------------------------------------------------------------- */

static void teos_draw_index_item(const DRAWITEMSTRUCT *dis) {
    RECT r = dis->rcItem;
    HBRUSH bg = CreateSolidBrush((dis->itemState & ODS_SELECTED) ? g_th.c.accent_soft : g_th.c.sidebar);
    FillRect(dis->hDC, &r, bg);
    DeleteObject(bg);
    if (dis->itemID == (UINT)-1) return;

    wchar_t text[256];
    text[0] = 0;
    SendMessageW(dis->hwndItem, LB_GETTEXT, dis->itemID, (LPARAM)text);
    BOOL sel = (dis->itemState & ODS_SELECTED) != 0;
    if (sel) {
        RECT bar = { r.left + 4, r.top + 7, r.left + 7, r.bottom - 7 };
        HBRUSH ab = CreateSolidBrush(g_th.c.accent);
        FillRect(dis->hDC, &bar, ab);
        DeleteObject(ab);
    }
    SetBkMode(dis->hDC, TRANSPARENT);
    HFONT use = g.font_mono ? g.font_mono : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HFONT of = (HFONT)SelectObject(dis->hDC, use);
    int split = -1;
    if (text[0] == L'#') {
        int i = 1;
        while (text[i] >= L'0' && text[i] <= L'9') i++;
        if (i > 1 && text[i] == L' ') split = i;
    }
    RECT tr = r;
    tr.left += 16;
    tr.right -= 10;
    if (split > 0) {
        SetTextColor(dis->hDC, g_th.c.accent);
        RECT ir = tr;
        ir.right = ir.left + 40;
        DrawTextW(dis->hDC, text, split, &ir, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        SetTextColor(dis->hDC, sel ? g_th.c.text : g_th.c.lv_text);
        tr.left += 42;
        DrawTextW(dis->hDC, text + split + 1, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else {
        SetTextColor(dis->hDC, g_th.c.text);
        DrawTextW(dis->hDC, text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    SelectObject(dis->hDC, of);
}

static void teos_draw_nav_item(const DRAWITEMSTRUCT *dis) {
    int idx = (int)dis->CtlID - ID_NAV_BASE;
    if (idx < 0 || idx > 5) return;
    static const wchar_t *names[6] = { L"Planets", L"Ships", L"Enemies", L"Players", L"Items", L"Time" };
    static const wchar_t *nums[6] = { L"01", L"02", L"03", L"04", L"05", L"06" };
    int counts[6] = { g.planet_count, g.ship_count, g.enemy_count, g.trader_count, g.has_game ? GAME_ITEM_COUNT : 0, 0 };
    int dirty[6] = { g.planets_dirty, g.ships_dirty, g.enemies_dirty, g.traders_dirty, g.game_dirty, g.time_dirty };
    int loaded[6] = { g.has_planets, g.has_ships, g.has_enemies, g.has_traders, g.has_game, g.has_time };
    int sel = g.hMainTab ? TabCtrl_GetCurSel(g.hMainTab) : 0;
    BOOL selected = (idx == sel);
    BOOL hot = (g_th.hot_btn == dis->hwndItem) || ((dis->itemState & ODS_SELECTED) != 0);

    RECT full = dis->rcItem;
    FillRect(dis->hDC, &full, g_th.br_sidebar);
    RECT r = full;
    InflateRect(&r, -2, -3);
    if (selected) teos_fill_round_rect(dis->hDC, &r, g_th.c.accent_soft, g_th.c.accent, 8);
    else if (hot) teos_fill_round_rect(dis->hDC, &r, g_th.c.surface_alt, g_th.c.border, 8);

    SetBkMode(dis->hDC, TRANSPARENT);
    HFONT cap = g.font_caption ? g.font_caption : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HFONT of = (HFONT)SelectObject(dis->hDC, cap);
    SetTextColor(dis->hDC, g_th.c.accent);
    RECT nr = { r.left + 12, r.top, r.left + 40, r.bottom };
    DrawTextW(dis->hDC, nums[idx], -1, &nr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(dis->hDC, selected && g.font_bold ? g.font_bold : (g.font_ui ? g.font_ui : cap));
    SetTextColor(dis->hDC, selected ? g_th.c.text : g_th.c.text_muted);
    RECT name = { r.left + 46, r.top, r.right - 88, r.bottom };
    DrawTextW(dis->hDC, names[idx], -1, &name, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    wchar_t extra[32];
    if (!loaded[idx]) wcscpy(extra, L"\u2014");
    else if (idx == 5) swprintf(extra, 32, L"Day %d%s", (int)g.game_day, dirty[idx] ? L" *" : L"");
    else swprintf(extra, 32, L"%d%s", counts[idx], dirty[idx] ? L" *" : L"");
    SelectObject(dis->hDC, g.font_mono ? g.font_mono : cap);
    SetTextColor(dis->hDC, dirty[idx] ? g_th.c.accent : g_th.c.text_muted);
    RECT er = { r.right - 86, r.top, r.right - 10, r.bottom };
    DrawTextW(dis->hDC, extra, -1, &er, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dis->hDC, of);
}

static BOOL teos_draw_subnav(const DRAWITEMSTRUCT *dis) {
    int id = (int)dis->CtlID;
    HWND tab = NULL;
    int idx = -1;
    if (id >= ID_PSUB_BTN0 && id <= ID_PSUB_BTN2) { tab = g.hPSubTab; idx = id - ID_PSUB_BTN0; }
    else if (id >= ID_ESUB_BTN0 && id <= ID_ESUB_BTN1) { tab = g.hESubTab; idx = id - ID_ESUB_BTN0; }
    else if (id >= ID_TSUB_BTN0 && id <= ID_TSUB_BTN1) { tab = g.hTSubTab; idx = id - ID_TSUB_BTN0; }
    else if (id >= ID_ISUB_BTN0 && id <= ID_ISUB_BTN1) { tab = g.hISubTab; idx = id - ID_ISUB_BTN0; }
    else return FALSE;

    int sel = tab ? TabCtrl_GetCurSel(tab) : 0;
    BOOL selected = (idx == sel);
    BOOL hot = (g_th.hot_btn == dis->hwndItem);
    RECT r = dis->rcItem;
    FillRect(dis->hDC, &r, g_th.br_surface);
    if (hot && !selected) {
        RECT wash = r;
        wash.bottom -= 2;
        HBRUSH hb = CreateSolidBrush(g_th.c.surface_alt);
        FillRect(dis->hDC, &wash, hb);
        DeleteObject(hb);
    }
    RECT line = { r.left + 8, r.bottom - 2, r.right - 8, r.bottom };
    HBRUSH lb = CreateSolidBrush(selected ? g_th.c.accent : g_th.c.border);
    FillRect(dis->hDC, &line, lb);
    DeleteObject(lb);

    wchar_t cap[80];
    GetWindowTextW(dis->hwndItem, cap, 80);
    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, selected ? g_th.c.text : g_th.c.text_muted);
    HFONT font = selected ? (g.font_bold ? g.font_bold : g.font_ui) : g.font_ui;
    HFONT of = font ? (HFONT)SelectObject(dis->hDC, font) : NULL;
    RECT tr = r;
    tr.bottom -= 4;
    DrawTextW(dis->hDC, cap, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    if (of) SelectObject(dis->hDC, of);
    return TRUE;
}

static void activate_subtab(HWND tab, int idx) {
    if (!tab || idx < 0) return;
    TabCtrl_SetCurSel(tab, idx);
    NMHDR nm;
    nm.hwndFrom = tab;
    nm.idFrom = (UINT_PTR)GetDlgCtrlID(tab);
    nm.code = TCN_SELCHANGE;
    SendMessageW(g.hwnd, WM_NOTIFY, nm.idFrom, (LPARAM)&nm);
    HWND parent = GetParent(tab);
    int base = 0, n = 0;
    if (tab == g.hPSubTab) { base = ID_PSUB_BTN0; n = 3; }
    else if (tab == g.hESubTab) { base = ID_ESUB_BTN0; n = 2; }
    else if (tab == g.hTSubTab) { base = ID_TSUB_BTN0; n = 2; }
    else if (tab == g.hISubTab) { base = ID_ISUB_BTN0; n = 2; parent = g.hPanes[4]; }
    for (int i = 0; i < n; i++) {
        HWND b = parent ? GetDlgItem(parent, base + i) : NULL;
        if (b) InvalidateRect(b, NULL, FALSE);
    }
}

static LRESULT CALLBACK NavWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND || msg == WM_NOTIFY) return SendMessageW(g.hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g_th.br_sidebar);

        HPEN pen = CreatePen(PS_SOLID, 1, g_th.c.border);
        HPEN op = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, rc.right - 1, 0, NULL);
        LineTo(hdc, rc.right - 1, rc.bottom);
        if (g_nav_footer > 8) {
            MoveToEx(hdc, 18, g_nav_footer - 8, NULL);
            LineTo(hdc, rc.right - 18, g_nav_footer - 8);
        }
        SelectObject(hdc, op);
        DeleteObject(pen);

        RECT logo = { 20, 20, 58, 58 };
        teos_fill_round_rect(hdc, &logo, g_th.c.accent, g_th.c.accent, 12);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_th.c.accent_text);
        HFONT mark = g.font_bold ? g.font_bold : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HFONT of = (HFONT)SelectObject(hdc, mark);
        DrawTextW(hdc, L"TE", -1, &logo, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, g_th.c.text);
        RECT wr = { 70, 16, rc.right - 8, 44 };
        SelectObject(hdc, g.font_bold ? g.font_bold : mark);
        DrawTextW(hdc, L"P:TEOS Config", -1, &wr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SetTextColor(hdc, g_th.c.text_muted);
        SelectObject(hdc, g.font_caption ? g.font_caption : mark);
        RECT kr = { 72, 44, rc.right - 8, 64 };
        DrawTextW(hdc, L"DATA EDITOR", -1, &kr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(hdc, of);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_DRAWITEM) {
        DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
        int id = (int)dis->CtlID;
        if (id >= ID_NAV_BASE && id < ID_NAV_BASE + 6) {
            teos_draw_nav_item(dis);
            return TRUE;
        }
        if (teos_handle_draw_item(dis)) return TRUE;
    }
    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN) {
        LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
        if (r) return r;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK HeaderWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        wchar_t title[256];
        GetWindowTextW(hwnd, title, 256);
        FillRect(hdc, &rc, g_th.br_surface);
        RECT mark = { 0, (rc.bottom - 14) / 2, 3, (rc.bottom - 14) / 2 + 14 };
        HBRUSH ab = CreateSolidBrush(g_th.c.accent);
        FillRect(hdc, &mark, ab);
        DeleteObject(ab);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_th.c.text);
        HFONT use = g.font_section ? g.font_section : (g.font_bold ? g.font_bold : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        HFONT of = (HFONT)SelectObject(hdc, use);
        RECT tr = rc;
        tr.left += 12;
        DrawTextW(hdc, title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(hdc, of);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_SETTEXT) {
        LRESULT r = DefWindowProcW(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, NULL, FALSE);
        return r;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK SidebarWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND || msg == WM_NOTIFY) return SendMessageW(g.hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return teos_sidebar_erase(hwnd, (HDC)wp);
    if (msg == WM_MEASUREITEM) {
        MEASUREITEMSTRUCT *mi = (MEASUREITEMSTRUCT *)lp;
        if (mi && mi->CtlType == ODT_LISTBOX) {
            mi->itemHeight = 30;
            return TRUE;
        }
    }
    if (msg == WM_DRAWITEM) {
        DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
        if (dis && dis->CtlType == ODT_LISTBOX) {
            teos_draw_index_item(dis);
            return TRUE;
        }
        if (dis && teos_handle_draw_item(dis)) return TRUE;
    }
    if (msg == WM_CTLCOLORSTATIC) {
        SetBkMode((HDC)wp, TRANSPARENT);
        SetTextColor((HDC)wp, g_th.c.accent);
        return (LRESULT)g_th.br_sidebar;
    }
    if (msg == WM_CTLCOLORLISTBOX) {
        LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
        if (r) return r;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND teos_create_header(HWND parent, const wchar_t *text) {
    return CreateWindowExW(0, L"TeosHeader", text,
                           WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                           0, 0, 400, 26, parent, NULL, GetModuleHandleW(NULL), NULL);
}

static LRESULT CALLBACK ChromeWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND || msg == WM_NOTIFY) return SendMessageW(g.hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        HDC hdc = (HDC)wp;
        FillRect(hdc, &rc, g_th.br_toolbar);
        HPEN pen = CreatePen(PS_SOLID, 1, g_th.c.toolbar_border);
        HPEN op = (HPEN)SelectObject(hdc, pen);
        MoveToEx(hdc, 0, rc.bottom - 1, NULL);
        LineTo(hdc, rc.right, rc.bottom - 1);
        if (g_chrome_split > 24 && g_chrome_split < rc.right) {
            MoveToEx(hdc, g_chrome_split, 16, NULL);
            LineTo(hdc, g_chrome_split, rc.bottom - 16);
        }
        SelectObject(hdc, op);
        DeleteObject(pen);
        RECT mark = { 0, rc.bottom - 2, 42, rc.bottom };
        HBRUSH gold = CreateSolidBrush(g_th.c.accent);
        FillRect(hdc, &mark, gold);
        DeleteObject(gold);
        return 1;
    }
    if (msg == WM_DRAWITEM) {
        if (teos_handle_draw_item((const DRAWITEMSTRUCT *)lp)) return TRUE;
    }
    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN || msg == WM_CTLCOLOREDIT) {
        LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
        if (r) return r;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK PanelWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND || msg == WM_NOTIFY) return SendMessageW(g.hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return teos_panel_erase(hwnd, (HDC)wp);
    if (msg == WM_DRAWITEM) {
        DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
        if (dis && dis->CtlType == ODT_LISTBOX) {
            teos_draw_index_item(dis);
            return TRUE;
        }
        if (dis && teos_draw_subnav(dis)) return TRUE;
        if (dis && teos_handle_draw_item(dis)) return TRUE;
    }
    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN ||
        msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX) {
        LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
        if (r) return r;
    }
    if (msg == WM_VSCROLL) {
        teos_scroll_code(hwnd, LOWORD(wp), (int)HIWORD(wp));
        return 0;
    }
    if (msg == WM_MOUSEWHEEL && GetPropW(hwnd, L"TeosContent")) {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        teos_scroll_code(hwnd, delta > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void layout_status_parts(void) {
    if (!g.hStatus || !g.hwnd) return;
    RECT cr;
    GetClientRect(g.hwnd, &cr);
    int w = cr.right;
    if (w < 80) return;
    int parts[2];
    parts[0] = w - 150;
    if (parts[0] < 40) parts[0] = w / 2;
    parts[1] = -1;
    SendMessageW(g.hStatus, SB_SETPARTS, 2, (LPARAM)parts);
    SendMessageW(g.hStatus, SB_SETTEXTW, 1, (LPARAM)L"P:TEOS Config");
}

static void layout_chrome(HWND hwnd) {
    RECT cr;
    GetClientRect(hwnd, &cr);
    int bottom = teos_content_bottom(hwnd);
    if (g.hNav) {
        SetWindowPos(g.hNav, NULL, 0, 0, TEOS_NAV_W, bottom, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    if (g.hToolbar) {
        SetWindowPos(g.hToolbar, NULL, TEOS_NAV_W, 0, cr.right - TEOS_NAV_W, TEOS_TOOLBAR_H, SWP_NOZORDER | SWP_NOACTIVATE);
    }

    int nav_h = bottom;
    int y = 84;
    for (int i = 0; i < 6; i++) {
        if (g.hNavBtn[i]) {
            SetWindowPos(g.hNavBtn[i], NULL, 12, y, TEOS_NAV_W - 24, 44, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        y += 48;
    }
    HWND theme = g.hNav ? GetDlgItem(g.hNav, ID_BTN_THEME) : NULL;
    int theme_y = nav_h - 20 - 36;
    if (theme_y < y) theme_y = y;
    if (theme) SetWindowPos(theme, NULL, 14, theme_y, TEOS_NAV_W - 28, 36, SWP_NOZORDER | SWP_NOACTIVATE);
    g_nav_footer = theme_y - 74;
    HWND usnum = g.hNav ? GetDlgItem(g.hNav, ID_CHK_USNUM) : NULL;
    if (usnum) SetWindowPos(usnum, NULL, 18, theme_y - 28, TEOS_NAV_W - 36, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hDirCaption) SetWindowPos(g.hDirCaption, NULL, 18, g_nav_footer, TEOS_NAV_W - 36, 16, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hDirLabel) SetWindowPos(g.hDirLabel, NULL, 18, g_nav_footer + 16, TEOS_NAV_W - 36, 22, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hNav) InvalidateRect(g.hNav, NULL, FALSE);

    const int btn_h = 34;
    const int btn_y = (TEOS_TOOLBAR_H - btn_h) / 2;
    HWND btns[] = {
        GetDlgItem(g.hToolbar, ID_BTN_OPEN), GetDlgItem(g.hToolbar, ID_BTN_RELOAD),
        GetDlgItem(g.hToolbar, ID_BTN_SAVE_CUR), GetDlgItem(g.hToolbar, ID_BTN_SAVE_ALL),
        GetDlgItem(g.hToolbar, ID_BTN_BACKUP), GetDlgItem(g.hToolbar, ID_BTN_COLOR_EDIT),
        GetDlgItem(g.hToolbar, ID_BTN_PATCH_DOS),
    };
    int bw[] = { 118, 82, 100, 96, 108, 132, 136 };
    int widths = 0;
    for (int i = 0; i < 7; i++) widths += bw[i];
    int gaps = 8 * 6;
    RECT tb;
    if (g.hToolbar) GetClientRect(g.hToolbar, &tb);
    else tb.right = cr.right;
    int reserve = 210;
    int room = tb.right - 16 - reserve - gaps;
    if (room < widths && widths > 0 && room > 280) {
        for (int i = 0; i < 7; i++) {
            bw[i] = bw[i] * room / widths;
            if (bw[i] < 68) bw[i] = 68;
        }
        widths = 0;
        for (int i = 0; i < 7; i++) widths += bw[i];
    }
    int x = tb.right - 12 - widths - gaps;
    if (x < 12) x = 12;
    g_chrome_split = x - 14;
    for (int i = 0; i < 7; i++) {
        if (btns[i]) {
            SetWindowPos(btns[i], NULL, x, btn_y, bw[i], btn_h, SWP_NOZORDER | SWP_NOACTIVATE);
            x += bw[i] + 8;
        }
    }
    int title_w = g_chrome_split - 28;
    if (title_w < 48) title_w = 48;
    if (g.hAppTitle) SetWindowPos(g.hAppTitle, NULL, 22, 14, title_w, 28, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hAppSubtitle) SetWindowPos(g.hAppSubtitle, NULL, 22, 44, title_w, 18, SWP_NOZORDER | SWP_NOACTIVATE);
    if (g.hToolbar) InvalidateRect(g.hToolbar, NULL, TRUE);
}

static LRESULT CALLBACK SplitWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    static int grab;
    if (msg == WM_SETCURSOR) {
        SetCursor(LoadCursorW(NULL, IDC_SIZEWE));
        return TRUE;
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_LBUTTONDOWN) {
        POINT pt;
        GetCursorPos(&pt);
        HWND pane = GetParent(hwnd);
        if (pane) ScreenToClient(pane, &pt);
        grab = pt.x - g_index_w;
        SetCapture(hwnd);
        return 0;
    }
    if (msg == WM_LBUTTONUP) {
        if (GetCapture() == hwnd) ReleaseCapture();
        return 0;
    }
    if (msg == WM_MOUSEMOVE && GetCapture() == hwnd) {
        POINT pt;
        GetCursorPos(&pt);
        HWND pane = GetParent(hwnd);
        if (pane) ScreenToClient(pane, &pt);
        int w = pt.x - grab;
        if (w < 200) w = 200;
        if (w > 640) w = 640;
        if (w != g_index_w) {
            g_index_w = w;
            layout_tab_contents();
        }
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (g_th.br_window) FillRect(hdc, &rc, g_th.br_window);
        HPEN pen = CreatePen(PS_SOLID, 2, g_th.c.accent);
        HPEN old = (HPEN)SelectObject(hdc, pen);
        int x = (rc.left + rc.right) / 2;
        MoveToEx(hdc, x, 10, NULL);
        LineTo(hdc, x, rc.bottom - 10);
        SelectObject(hdc, old);
        DeleteObject(pen);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static wchar_t g_tip_text[300];
static int g_tip_item = -1;
static HWND g_tip_list;
static HWND g_tip_popup;

static LRESULT CALLBACK TipWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    (void)wp; (void)lp;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HBRUSH bg = CreateSolidBrush(RGB(32, 26, 18));
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(212, 164, 84));
        HPEN oldp = (HPEN)SelectObject(hdc, pen);
        HBRUSH oldb = (HBRUSH)SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(hdc, 0, 0, rc.right, rc.bottom);
        SelectObject(hdc, oldb);
        SelectObject(hdc, oldp);
        DeleteObject(pen);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(244, 236, 220));
        HFONT font = g.font_ui ? g.font_ui : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HFONT of = (HFONT)SelectObject(hdc, font);
        RECT tr = rc;
        InflateRect(&tr, -8, -2);
        DrawTextW(hdc, g_tip_text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(hdc, of);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void teos_hide_list_tip(HWND list) {
    (void)list;
    if (g_tip_popup) ShowWindow(g_tip_popup, SW_HIDE);
    g_tip_item = -1;
    g_tip_list = NULL;
}

static void teos_show_list_tip(HWND list, int x, int y) {
    if (!g_tip_text[0]) { teos_hide_list_tip(list); return; }
    if (!g_tip_popup) {
        g_tip_popup = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            L"TeosTip", L"", WS_POPUP, 0, 0, 10, 10, g.hwnd, NULL, GetModuleHandleW(NULL), NULL);
    }
    if (!g_tip_popup) return;
    HDC hdc = GetDC(g_tip_popup);
    HFONT font = g.font_ui ? g.font_ui : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HFONT of = (HFONT)SelectObject(hdc, font);
    SIZE sz = {0, 0};
    GetTextExtentPoint32W(hdc, g_tip_text, (int)wcslen(g_tip_text), &sz);
    SelectObject(hdc, of);
    ReleaseDC(g_tip_popup, hdc);
    int tw = sz.cx + 18;
    int th = (sz.cy > 0 ? sz.cy : 16) + 8;
    if (tw > 640) tw = 640;
    POINT pt = { x + 14, y + 22 };
    ClientToScreen(list, &pt);
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    if (pt.x + tw > work.right - 8) pt.x = work.right - tw - 8;
    if (pt.y + th > work.bottom - 8) pt.y = pt.y - th - 28;
    SetWindowPos(g_tip_popup, HWND_TOPMOST, pt.x, pt.y, tw, th, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(g_tip_popup, NULL, TRUE);
}

static LRESULT CALLBACK teos_index_list_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_MOUSEMOVE) {
        int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        DWORD hit = (DWORD)SendMessageW(hwnd, LB_ITEMFROMPOINT, 0, MAKELPARAM(x, y));
        int idx = HIWORD(hit) ? -1 : (int)LOWORD(hit);
        if (idx != g_tip_item || hwnd != g_tip_list) {
            g_tip_item = idx;
            g_tip_list = hwnd;
            g_tip_text[0] = 0;
            if (idx >= 0) SendMessageW(hwnd, LB_GETTEXT, (WPARAM)idx, (LPARAM)g_tip_text);
            int show = 0;
            if (idx >= 0 && g_tip_text[0]) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                HDC hdc = GetDC(hwnd);
                HFONT f = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
                HFONT of = f ? (HFONT)SelectObject(hdc, f) : NULL;
                SIZE sz = {0, 0};
                GetTextExtentPoint32W(hdc, g_tip_text, (int)wcslen(g_tip_text), &sz);
                if (of) SelectObject(hdc, of);
                ReleaseDC(hwnd, hdc);
                show = sz.cx + 28 > (rc.right - rc.left);
            }
            if (show) teos_show_list_tip(hwnd, x, y);
            else teos_hide_list_tip(hwnd);
        }
        TRACKMOUSEEVENT tme;
        memset(&tme, 0, sizeof(tme));
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd;
        TrackMouseEvent(&tme);
    }
    if (msg == WM_MOUSELEAVE || msg == WM_VSCROLL || msg == WM_HSCROLL) teos_hide_list_tip(hwnd);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK teos_clipped_label_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_MOUSEMOVE) {
        int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        wchar_t text[400];
        text[0] = 0;
        GetWindowTextW(hwnd, text, 400);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HDC hdc = GetDC(hwnd);
        HFONT f = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
        HFONT of = f ? (HFONT)SelectObject(hdc, f) : NULL;
        SIZE sz = {0, 0};
        GetTextExtentPoint32W(hdc, text, (int)wcslen(text), &sz);
        if (of) SelectObject(hdc, of);
        ReleaseDC(hwnd, hdc);
        if (text[0] && sz.cx + 8 > (rc.right - rc.left)) {
            if (hwnd != g_tip_list || wcscmp(g_tip_text, text) != 0) {
                g_tip_list = hwnd;
                g_tip_item = -2;
                wcsncpy(g_tip_text, text, 299);
                g_tip_text[299] = 0;
                teos_show_list_tip(hwnd, x, y);
            }
        } else if (g_tip_list == hwnd) {
            teos_hide_list_tip(hwnd);
        }
        TRACKMOUSEEVENT tme;
        memset(&tme, 0, sizeof(tme));
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd;
        TrackMouseEvent(&tme);
    }
    if (msg == WM_MOUSELEAVE && g_tip_list == hwnd) teos_hide_list_tip(hwnd);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static void teos_arm_index_list(HWND list) {
    if (!list || !g.hwnd) return;
    SetWindowSubclass(list, teos_index_list_proc, 8, 0);
}

static void build_ui(HWND hwnd) {
    teos_theme_init(hwnd, 1);
    g.font_display = CreateFontW(-28, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Variable Display");
    g.font_section = CreateFontW(-18, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Variable Text");
    g.font_ui   = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Variable Text");
    g.font_bold = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Variable Text");
    g.font_caption = CreateFontW(-12, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Variable Text");
    g.font_subtitle = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Variable Text");
    g.font_mono = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Cascadia Mono");
    teos_theme_bind_fonts(g.font_display, g.font_section, g.font_ui, g.font_caption, g.font_mono);

    g.hNav = CreateWindowExW(0, L"TeosNav", NULL,
                             WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                             0, 0, TEOS_NAV_W, 700, hwnd, NULL, GetModuleHandleW(NULL), NULL);
    static const wchar_t *nav_names[6] = { L"Planets", L"Ships", L"Enemies", L"Players", L"Items", L"Time" };
    for (int i = 0; i < 6; i++) {
        g.hNavBtn[i] = make_ctrl(L"BUTTON", nav_names[i], BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hNav, ID_NAV_BASE + i, g.font_ui);
    }
    g.hDirCaption = make_ctrl(L"STATIC", L"DATA FOLDER", SS_LEFT, 0, 0, 0, 10, 10, g.hNav, 0, g.font_caption);
    g.hDirLabel = make_ctrl(L"STATIC", L"", SS_LEFT | SS_NOTIFY | SS_PATHELLIPSIS | SS_ENDELLIPSIS, 0,
                            0, 0, 10, 10, g.hNav, 0, g.font_mono);
    make_ctrl(L"BUTTON", L"US numbers ($, commas)", BS_AUTOCHECKBOX, 0, 14, 620, 220, 22, g.hNav, ID_CHK_USNUM, g.font_ui);
    make_ctrl(L"BUTTON", L"Light appearance", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hNav, ID_BTN_THEME, g.font_ui);

    g.hToolbar = CreateWindowExW(0, L"TeosChrome", NULL,
                                 WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                                 TEOS_NAV_W, 0, 800, TEOS_TOOLBAR_H, hwnd, NULL,
                                 GetModuleHandleW(NULL), NULL);
    g_th.hwnd_toolbar = g.hToolbar;

    g.hAppTitle = make_ctrl(L"STATIC", L"Planets", SS_LEFT | SS_NOPREFIX, 0,
                            22, 14, 320, 28, g.hToolbar, 0, g.font_section);
    g.hAppSubtitle = make_ctrl(L"STATIC", L"Worlds, ports, ownership, and trade", SS_LEFT | SS_NOPREFIX | SS_NOTIFY | SS_ENDELLIPSIS, 0,
                               22, 44, 420, 18, g.hToolbar, 0, g.font_subtitle);

    make_ctrl(L"BUTTON", L"Open Folder\u2026", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_OPEN, g.font_ui);
    make_ctrl(L"BUTTON", L"Reload", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_RELOAD, g.font_ui);
    make_ctrl(L"BUTTON", L"Save Tab", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_SAVE_CUR, g.font_bold);
    make_ctrl(L"BUTTON", L"Save All", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_SAVE_ALL, g.font_bold);
    make_ctrl(L"BUTTON", L"Backup All", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_BACKUP, g.font_ui);
    make_ctrl(L"BUTTON", L"Colors\u2026", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_COLOR_EDIT, g.font_ui);
    make_ctrl(L"BUTTON", L"DOS Fix / Patch", BS_OWNERDRAW, 0, 0, 0, 10, 10, g.hToolbar, ID_BTN_PATCH_DOS, g.font_ui);

    /* Hidden tab control keeps the existing section index. The rail is the visible navigation. */
    g.hMainTab = make_ctrl(WC_TABCONTROLW, L"", WS_CLIPSIBLINGS, 0, 0, 0, 0, 0, hwnd, ID_MAIN_TAB, g.font_ui);
    const wchar_t *tnames[6] = { L"Planets", L"Ships", L"Enemies", L"Players", L"Items", L"Time" };
    TCITEMW ti = {0}; ti.mask = TCIF_TEXT;
    for (int i = 0; i < 6; i++) { ti.pszText = (LPWSTR)tnames[i]; TabCtrl_InsertItem(g.hMainTab, i, &ti); }

    g.hStatus = CreateWindowExW(0, STATUSCLASSNAMEW, NULL, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)ID_STATUS, GetModuleHandleW(NULL), NULL);
    teos_watch_status(g.hStatus);
    ShowWindow(g.hMainTab, SW_HIDE);

    for (int i = 0; i < 6; i++) g.hPanes[i] = make_panel(hwnd, 0, 0, 400, 400, i == 0);

    /* ================= TAB 0: PLANETS ================= */
    HWND pp = g.hPanes[0];
    g.hPSidebar = CreateWindowExW(0, L"TeosSidebar", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                  0, 0, 240, 520, pp, NULL, GetModuleHandleW(NULL), NULL);
    g.hPSideLbl = make_ctrl(L"STATIC", L"RECORD INDEX", SS_LEFT, 0, 8, 6, 180, 14, g.hPSidebar, 0, g.font_caption);
    g.hPList = make_ctrl(L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS,
                         0, 0, 0, 228, 480, g.hPSidebar, ID_P_LIST, g.font_mono);
    make_ctrl(L"BUTTON", L"+ Add Planet (Clone #1)", BS_PUSHBUTTON, 0, 0, 520, 240, 28, pp, ID_P_ADD, g.font_ui);
    g.hPHeader = teos_create_header(pp, L"No planet selected");
    make_ctrl(L"BUTTON", L"Apply Changes", BS_PUSHBUTTON, 0, 848, 0, 110, 26, pp, ID_P_APPLY, g.font_ui);
    make_ctrl(L"BUTTON", L"Revert",        BS_PUSHBUTTON, 0, 964, 0,  96, 26, pp, ID_P_REVERT, g.font_ui);

    g.hPSubTab = make_ctrl(WC_TABCONTROLW, L"", WS_CLIPSIBLINGS, 0, 0, 0, 0, 0, pp, ID_P_SUBTAB, g.font_ui);
    ti.pszText = L"General & Descriptions"; TabCtrl_InsertItem(g.hPSubTab, 0, &ti);
    ti.pszText = L"Attributes & Ownership"; TabCtrl_InsertItem(g.hPSubTab, 1, &ti);
    ti.pszText = L"Trade Rates (40 Items)"; TabCtrl_InsertItem(g.hPSubTab, 2, &ti);
    make_ctrl(L"BUTTON", L"General", BS_OWNERDRAW, 0, 0, 0, 10, 10, pp, ID_PSUB_BTN0, g.font_ui);
    make_ctrl(L"BUTTON", L"Attributes", BS_OWNERDRAW, 0, 0, 0, 10, 10, pp, ID_PSUB_BTN1, g.font_ui);
    make_ctrl(L"BUTTON", L"Trade Rates", BS_OWNERDRAW, 0, 0, 0, 10, 10, pp, ID_PSUB_BTN2, g.font_ui);
    ShowWindow(g.hPSubTab, SW_HIDE);

    g.hPSubGen   = make_panel(pp, 262, 62, 790, 512, 1);
    g.hPSubAttr  = make_panel(pp, 262, 62, 790, 512, 0);
    g.hPSubRates = make_panel(pp, 262, 62, 790, 512, 0);

    int y = 6;
    make_ctrl(L"STATIC", L"Planet Name (50):", SS_LEFT, 0, 4, y+3, 145, 20, g.hPSubGen, 0, g.font_ui);
    g.hPName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, 152, y, 626, 22, g.hPSubGen, ID_P_NAME, g.font_mono); y += 28;
    make_ctrl(L"STATIC", L"Trading Center (40):", SS_LEFT, 0, 4, y+3, 145, 20, g.hPSubGen, 0, g.font_ui);
    g.hPTcName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, 152, y, 626, 22, g.hPSubGen, ID_P_TC_NAME, g.font_mono); y += 28;
    make_ctrl(L"STATIC", L"Trader Name (40):", SS_LEFT, 0, 4, y+3, 145, 20, g.hPSubGen, 0, g.font_ui);
    g.hPTraderName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, 152, y, 420, 22, g.hPSubGen, ID_P_TRADER_NAME, g.font_mono);
    g.hPGenderM = make_ctrl(L"BUTTON", L"Male",   BS_AUTORADIOBUTTON | WS_GROUP, 0, 586, y+2, 65, 20, g.hPSubGen, ID_P_GENDER_M, g.font_ui);
    g.hPGenderF = make_ctrl(L"BUTTON", L"Female", BS_AUTORADIOBUTTON,            0, 656, y+2, 75, 20, g.hPSubGen, ID_P_GENDER_F, g.font_ui); y += 28;
    make_ctrl(L"STATIC", L"Trader Looks (120):", SS_LEFT, 0, 4, y+3, 145, 20, g.hPSubGen, 0, g.font_ui);
    g.hPTraderLooks = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, 152, y, 626, 22, g.hPSubGen, ID_P_TRADER_LOOKS, g.font_mono); y += 30;
    make_ctrl(L"STATIC", L"Planet Description (5 lines, max 130 bytes each):", SS_LEFT, 0, 4, y, 500, 18, g.hPSubGen, 0, g.font_bold); y += 20;
    for (int i = 0; i < 5; i++) {
        wchar_t l[16]; swprintf(l, 16, L"Line %d:", i + 1);
        make_ctrl(L"STATIC", l, SS_LEFT, 0, 4, y+3, 60, 20, g.hPSubGen, 0, g.font_ui);
        g.hPDesc[i] = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, 68, y, 710, 22, g.hPSubGen, ID_P_DESC_0 + i, g.font_mono); y += 26;
    }
    y += 4; make_ctrl(L"STATIC", L"Trade Center Description (2 lines, max 100 bytes each):", SS_LEFT, 0, 4, y, 500, 18, g.hPSubGen, 0, g.font_bold); y += 20;
    for (int i = 0; i < 2; i++) {
        wchar_t l[16]; swprintf(l, 16, L"TC %d:", i + 1);
        make_ctrl(L"STATIC", l, SS_LEFT, 0, 4, y+3, 60, 20, g.hPSubGen, 0, g.font_ui);
        g.hPTcDesc[i] = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, 68, y, 710, 22, g.hPSubGen, ID_P_TCDESC_0 + i, g.font_mono); y += 26;
    }
    g.hPPreview = CreateWindowExW(WS_EX_CLIENTEDGE, L"TeosPreview", L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 4, y + 6, 774, 72, g.hPSubGen, (HMENU)(INT_PTR)ID_P_PREVIEW, GetModuleHandleW(NULL), NULL);
    g.hPColorBar = teos_create_color_bar(g.hPSubGen);
    g.hPGenBody = make_panel(g.hPSubGen, 0, 0, 760, 380, 1);

    static const wchar_t *pflags[8] = {
        L"Intergalactic Bank", L"The Alliance Base (HQ)", L"Maraken Base (HQ)", L"Dreamor Temple",
        L"Gossip Wall Enabled", L"Forbid Eden Warp", L"Utopia Defense Enabled", L"Planet Deleted (soft-delete)"
    };
    for (int i = 0; i < 8; i++) g.hPChk[i] = make_ctrl(L"BUTTON", pflags[i], BS_AUTOCHECKBOX, 0, (i%2)?380:18, 28+(i/2)*24, 320, 20, g.hPSubAttr, ID_P_CHK_BANK+i, g.font_ui);
    make_ctrl(L"BUTTON", L"Planet Flags", BS_GROUPBOX, 0, 4, 4, 774, 130, g.hPSubAttr, 0, g.font_bold);

    g.hPOwnAlly   = make_ctrl(L"BUTTON", L"Alliance (0)",     BS_AUTORADIOBUTTON | WS_GROUP, 0,  18, 172, 110, 22, g.hPSubAttr, ID_P_OWN_ALLY, g.font_ui);
    g.hPOwnMarak  = make_ctrl(L"BUTTON", L"Maraken (-1)",     BS_AUTORADIOBUTTON,            0, 134, 172, 114, 22, g.hPSubAttr, ID_P_OWN_MARAK, g.font_ui);
    g.hPOwnIndep  = make_ctrl(L"BUTTON", L"Independent (-2)", BS_AUTORADIOBUTTON,            0, 254, 172, 134, 22, g.hPSubAttr, ID_P_OWN_INDEP, g.font_ui);
    g.hPOwnPlayer = make_ctrl(L"BUTTON", L"Player #:",        BS_AUTORADIOBUTTON,            0, 396, 172,  82, 22, g.hPSubAttr, ID_P_OWN_PLAYER, g.font_ui);
    g.hPOwnNum    = make_ctrl(L"EDIT",   L"1", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP,      0, 482, 172,  76, 22, g.hPSubAttr, ID_P_OWN_NUM, g.font_mono);
    make_ctrl(L"BUTTON", L"Who owns this planet", BS_GROUPBOX, 0, 4, 146, 774, 62, g.hPSubAttr, 0, g.font_bold);

    struct { const wchar_t *l; HWND *h; int id; } pnums[7] = {
        { L"Population (int32):", &g.hPPop, ID_P_POP }, { L"Army On Planet (int32):", &g.hPArmy, ID_P_ARMY },
        { L"PLGRAPH Graphic #:",  &g.hPGfx, ID_P_GFX }, { L"Gross Income Today:",     &g.hPIncome, ID_P_INCOME },
        { L"Trades Today:",       &g.hPTrades, ID_P_TRADES }, { L"Utopian Power (int16):", &g.hPUPwr, ID_P_UPWR },
        { L"Utopian Fire (0..100):", &g.hPUFire, ID_P_UFIRE },
    };
    for (int i = 0; i < 7; i++) {
        int lx = (i%2)?400:18, ly = 248+(i/2)*34;
        make_ctrl(L"STATIC", pnums[i].l, SS_LEFT, 0, lx, ly+3, 185, 20, g.hPSubAttr, 0, g.font_ui);
        *pnums[i].h = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 0, lx+190, ly, 160, 22, g.hPSubAttr, pnums[i].id, g.font_mono);
    }
    make_ctrl(L"BUTTON", L"Planet Statistics & Defense", BS_GROUPBOX, 0, 4, 220, 774, 190, g.hPSubAttr, 0, g.font_bold);

    make_ctrl(L"BUTTON", L"Every planet except the two headquarters", BS_GROUPBOX, 0, 4, 420, 774, 118, g.hPSubAttr, 0, g.font_bold);
    g.hPIndepTitle = make_ctrl(L"STATIC", L"Non-headquarters worlds", SS_LEFT, 0, 18, 440, 420, 18, g.hPSubAttr, 0, g.font_bold);
    g.hPIndepHint = make_ctrl(L"STATIC",
        L"Sets the owner to Independent on every planet that is not the Alliance base or the Maraken base. Those two headquarters are left alone.",
        SS_LEFT, 0, 18, 460, 740, 32, g.hPSubAttr, 0, g.font_ui);
    make_ctrl(L"BUTTON", L"Set non-HQ planets to Independent", BS_PUSHBUTTON, 0, 18, 496, 300, 30, g.hPSubAttr, ID_P_SET_NONHQ_INDEP, g.font_ui);

    g.hPRatesShowAll = make_ctrl(L"BUTTON", L"Show unused slots (20-40)", BS_AUTOCHECKBOX, 0, 4, 6, 220, 22, g.hPSubRates, ID_P_RATES_SHOWALL, g.font_ui);
    make_ctrl(L"BUTTON", L"Set Shown to 100%", BS_PUSHBUTTON, 0, 504, 4, 130, 24, g.hPSubRates, ID_P_RATES_ALL100, g.font_ui);
    make_ctrl(L"BUTTON", L"Set Shown to 0%",   BS_PUSHBUTTON, 0, 640, 4, 136, 24, g.hPSubRates, ID_P_RATES_ALL0, g.font_ui);
    g.hPRatesLV = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,
                                  4, 34, 774, 434, g.hPSubRates, (HMENU)(INT_PTR)ID_P_RATES_LV, GetModuleHandleW(NULL), NULL);
    SendMessageW(g.hPRatesLV, WM_SETFONT, (WPARAM)g.font_mono, TRUE);
    ListView_SetExtendedListViewStyle(g.hPRatesLV, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const wchar_t *rc[5] = { L"#", L"Commodity (game.dat)", L"Base Price", L"Rate (%)", L"Effective Price" };
    int rw[5] = { 44, 290, 120, 110, 160 };
    for (int c = 0; c < 5; c++) { LVCOLUMNW lvc = {0}; lvc.mask = LVCF_TEXT|LVCF_WIDTH; lvc.pszText = (LPWSTR)rc[c]; lvc.cx = rw[c]; ListView_InsertColumn(g.hPRatesLV, c, &lvc); }
    g.hPRatesItemLbl = make_ctrl(L"STATIC", L"Select an item above:", SS_LEFT, 0, 4, 480, 340, 20, g.hPSubRates, 0, g.font_ui);
    make_ctrl(L"STATIC", L"Rate (%):", SS_LEFT, 0, 360, 480, 62, 20, g.hPSubRates, 0, g.font_ui);
    g.hPRatesEdit = make_ctrl(L"EDIT", L"100", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 426, 477, 84, 22, g.hPSubRates, ID_P_RATES_EDIT, g.font_mono);
    make_ctrl(L"BUTTON", L"Update Rate", BS_PUSHBUTTON, 0, 518, 476, 100, 24, g.hPSubRates, ID_P_RATES_SET, g.font_ui);
    SetWindowPos(g.hPSubTab, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);

    /* ================= TAB 1: SHIPS ================= */
    HWND ps = g.hPanes[1];
    g.hSSidebar = CreateWindowExW(0, L"TeosSidebar", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                  0, 0, 240, 520, ps, NULL, GetModuleHandleW(NULL), NULL);
    g.hSSideLbl = make_ctrl(L"STATIC", L"RECORD INDEX", SS_LEFT, 0, 8, 6, 180, 14, g.hSSidebar, 0, g.font_caption);
    g.hSList = make_ctrl(L"LISTBOX", L"", LBS_NOTIFY|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS,
                         0, 0, 0, 228, 480, g.hSSidebar, ID_S_LIST, g.font_mono);
    make_ctrl(L"BUTTON", L"+ Add Ship (Clone Selected)", BS_PUSHBUTTON, 0, 0, 522, 240, 28, ps, ID_S_ADD, g.font_ui);
    make_ctrl(L"BUTTON", L"Move Up",   BS_PUSHBUTTON, 0,   0, 554, 117, 28, ps, ID_S_UP, g.font_ui);
    make_ctrl(L"BUTTON", L"Move Down", BS_PUSHBUTTON, 0, 123, 554, 117, 28, ps, ID_S_DOWN, g.font_ui);
    g.hSHeader = teos_create_header(ps, L"No ship selected");
    g.hSColorBar = teos_create_color_bar(ps);
    make_ctrl(L"BUTTON", L"Apply Changes", BS_PUSHBUTTON, 0, 848, 0, 110, 26, ps, ID_S_APPLY, g.font_ui);
    make_ctrl(L"BUTTON", L"Revert",        BS_PUSHBUTTON, 0, 964, 0,  96, 26, ps, ID_S_REVERT, g.font_ui);

    y = 60;
    make_ctrl(L"STATIC", L"Ship Model (max 30):", SS_LEFT, 0, 268, y+3, 185, 20, ps, 0, g.font_ui);
    g.hSModel = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 456, y, 586, 22, ps, ID_S_MODEL, g.font_mono); y += 30;
    make_ctrl(L"STATIC", L"Ship Looks Like (max 8):", SS_LEFT, 0, 268, y+3, 185, 20, ps, 0, g.font_ui);
    g.hSLooks = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 456, y, 220, 22, ps, ID_S_LOOKS, g.font_mono);
    for (int i = 0; i < GLYPH_COUNT; i++) make_ctrl(L"BUTTON", GLYPHS[i], BS_PUSHBUTTON, 0, 686+i*32, y, 28, 22, ps, ID_S_GLYPH_BASE+i, g.font_mono);
    y += 30;
    make_ctrl(L"STATIC", L"ANSI File Name (max 8):", SS_LEFT, 0, 268, y+3, 185, 20, ps, 0, g.font_ui);
    g.hSAnsi = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 456, y, 220, 22, ps, ID_S_ANSI, g.font_mono); y += 30;
    make_ctrl(L"STATIC", L"Who can buy this ship:", SS_LEFT, 0, 268, y+3, 185, 20, ps, 0, g.font_ui);
    g.hSAvail = make_ctrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP, 0, 456, y, 250, 120, ps, ID_S_AVAIL, g.font_ui);
    SendMessageW(g.hSAvail, CB_ADDSTRING, 0, (LPARAM)L"0 - All Factions (Normal)");
    SendMessageW(g.hSAvail, CB_ADDSTRING, 0, (LPARAM)L"1 - Alliance Members Only");
    SendMessageW(g.hSAvail, CB_ADDSTRING, 0, (LPARAM)L"2 - Maraken Only"); y += 34;
    g.hSPreview = CreateWindowExW(WS_EX_CLIENTEDGE, L"TeosPreview", L"", WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS, 268, y, 774, 38, ps, (HMENU)(INT_PTR)ID_S_PREVIEW, GetModuleHandleW(NULL), NULL);
    make_ctrl(L"BUTTON", L"Ship Identity & Availability", BS_GROUPBOX, 0, 254, 34, 806, 206, ps, 0, g.font_bold);

    struct { const wchar_t *l; HWND *h; int id; } snums[11] = {
        { L"Price (int32):", &g.hSPrice, ID_S_PRICE }, { L"Ship Odds (int16):", &g.hSOdds, ID_S_ODDS },
        { L"Max Reactors:",  &g.hSReactors, ID_S_REACTORS }, { L"Jumps Per Day:", &g.hSJumps, ID_S_JUMPS },
        { L"Max Fighters:",  &g.hSMaxF, ID_S_MAX_F }, { L"Startout Fighters:", &g.hSStartF, ID_S_START_F },
        { L"Max Shields:",   &g.hSMaxS, ID_S_MAX_S }, { L"Startout Shields:",  &g.hSStartS, ID_S_START_S },
        { L"Max Torpedoes:", &g.hSTorps, ID_S_TORPS }, { L"Max Cargo Spaces:", &g.hSMaxCargo, ID_S_MAX_CARGO },
        { L"Cargo Bought With:", &g.hSBuyCargo, ID_S_BUY_CARGO },
    };
    for (int i = 0; i < 11; i++) {
        int lx = (i%2)?668:268, ly = 278+(i/2)*34;
        make_ctrl(L"STATIC", snums[i].l, SS_LEFT, 0, lx, ly+3, 195, 20, ps, 0, g.font_ui);
        *snums[i].h = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, lx+200, ly, 165, 22, ps, snums[i].id, g.font_mono);
    }
    make_ctrl(L"BUTTON", L"Ship Specifications & Pricing", BS_GROUPBOX, 0, 254, 250, 806, 246, ps, 0, g.font_bold);
    g.hSBulkHint = make_ctrl(L"STATIC",
        L"Changes who may buy every hull in ship.dat, not just the ship open above. Headquarters are not involved.",
        SS_LEFT, 0, 268, 532, 760, 32, ps, 0, g.font_ui);
    make_ctrl(L"BUTTON", L"Everyone", BS_PUSHBUTTON, 0, 268, 572, 156, 30, ps, ID_S_ALL_NORMAL, g.font_ui);
    make_ctrl(L"BUTTON", L"Alliance only", BS_PUSHBUTTON, 0, 432, 572, 156, 30, ps, ID_S_ALL_ALLY, g.font_ui);
    make_ctrl(L"BUTTON", L"Maraken only", BS_PUSHBUTTON, 0, 596, 572, 156, 30, ps, ID_S_ALL_MARAK, g.font_ui);
    g.hSBulkBox = make_ctrl(L"BUTTON", L"Who can buy every ship", BS_GROUPBOX, 0, 254, 508, 806, 112, ps, 0, g.font_bold);
    g.hSForm = make_panel(ps, 0, 0, 820, 640, 1);

    /* ================= TAB 2: Enemies (enemies.dat) ================= */
    HWND pe = g.hPanes[2];
    g.hEBanner = make_ctrl(L"STATIC", L"Enemies (enemies.dat) — computer opponents with stats and dialogue",
                           SS_LEFT, 0, 0, 0, 1040, 20, pe, 0, g.font_bold);
    g.hESidebar = CreateWindowExW(0, L"TeosSidebar", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                    0, 0, 240, 520, pe, NULL, GetModuleHandleW(NULL), NULL);
    g.hESideLbl = make_ctrl(L"STATIC", L"RECORD INDEX", SS_LEFT, 0, 8, 6, 180, 14, g.hESidebar, 0, g.font_caption);
    g.hEList = make_ctrl(L"LISTBOX", L"", LBS_NOTIFY|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS,
                         0, 0, 0, 228, 480, g.hESidebar, ID_E_LIST, g.font_mono);
    make_ctrl(L"BUTTON", L"+ Add NPC (Clone Selected)", BS_PUSHBUTTON, 0, 0, 554, 240, 28, pe, ID_E_ADD, g.font_ui);
    g.hEHeader = teos_create_header(pe, L"No NPC selected");
    make_ctrl(L"BUTTON", L"Apply Changes", BS_PUSHBUTTON, 0, 848, 20, 110, 26, pe, ID_E_APPLY, g.font_ui);
    make_ctrl(L"BUTTON", L"Revert",        BS_PUSHBUTTON, 0, 964, 20,  96, 26, pe, ID_E_REVERT, g.font_ui);

    g.hESubTab = make_ctrl(WC_TABCONTROLW, L"", WS_CLIPSIBLINGS, 0, 0, 0, 0, 0, pe, ID_E_SUBTAB, g.font_ui);
    ti.pszText = L"Stats & Ship";        TabCtrl_InsertItem(g.hESubTab, 0, &ti);
    ti.pszText = L"Dialogue (5 Lines)";  TabCtrl_InsertItem(g.hESubTab, 1, &ti);
    make_ctrl(L"BUTTON", L"Stats and Ship", BS_OWNERDRAW, 0, 0, 0, 10, 10, pe, ID_ESUB_BTN0, g.font_ui);
    make_ctrl(L"BUTTON", L"Dialogue", BS_OWNERDRAW, 0, 0, 0, 10, 10, pe, ID_ESUB_BTN1, g.font_ui);
    ShowWindow(g.hESubTab, SW_HIDE);
    g.hESubStats = make_panel(pe, 262, 82, 790, 492, 1);
    g.hESubText  = make_panel(pe, 262, 82, 790, 492, 0);

    y = 10;
    make_ctrl(L"STATIC", L"NPC Name (30):", SS_LEFT, 0, 8, y+3, 130, 20, g.hESubStats, 0, g.font_ui);
    g.hEName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 142, y, 240, 22, g.hESubStats, ID_E_NAME, g.font_mono);
    make_ctrl(L"STATIC", L"Organization:", SS_LEFT, 0, 404, y+3, 110, 20, g.hESubStats, 0, g.font_ui);
    g.hEOrg = make_ctrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP, 0, 520, y, 220, 110, g.hESubStats, ID_E_ORG, g.font_ui);
    SendMessageW(g.hEOrg, CB_ADDSTRING, 0, (LPARAM)L"0 - None");
    SendMessageW(g.hEOrg, CB_ADDSTRING, 0, (LPARAM)L"1 - The Alliance");
    SendMessageW(g.hEOrg, CB_ADDSTRING, 0, (LPARAM)L"2 - Maraken"); y += 30;

    make_ctrl(L"STATIC", L"Ship Name (30):", SS_LEFT, 0, 8, y+3, 130, 20, g.hESubStats, 0, g.font_ui);
    g.hEShipName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 142, y, 240, 22, g.hESubStats, ID_E_SHIPNAME, g.font_mono);
    g.hEGenderM = make_ctrl(L"BUTTON", L"Male",   BS_AUTORADIOBUTTON|WS_GROUP, 0, 404, y+2, 65, 20, g.hESubStats, ID_E_GENDER_M, g.font_ui);
    g.hEGenderF = make_ctrl(L"BUTTON", L"Female", BS_AUTORADIOBUTTON,          0, 474, y+2, 75, 20, g.hESubStats, ID_E_GENDER_F, g.font_ui);
    g.hEBlown   = make_ctrl(L"BUTTON", L"Blown Up", BS_AUTOCHECKBOX,           0, 566, y+2, 110, 20, g.hESubStats, ID_E_BLOWN, g.font_ui); y += 30;

    make_ctrl(L"STATIC", L"Ship Model (30):", SS_LEFT, 0, 8, y+3, 130, 20, g.hESubStats, 0, g.font_ui);
    g.hEModel = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 142, y, 240, 22, g.hESubStats, ID_E_MODEL, g.font_mono); y += 36;

    struct { const wchar_t *l; HWND *h; int id; } enums[14] = {
        { L"Experience:", &g.hEExp, ID_E_EXP },       { L"Space Bucks:", &g.hEBucks, ID_E_BUCKS },
        { L"Fighters:",   &g.hEFight, ID_E_FIGHT },   { L"Max Fighters:", &g.hEMaxF, ID_E_MAX_F },
        { L"Shields:",    &g.hEShield, ID_E_SHIELD }, { L"Max Shields:",  &g.hEMaxS, ID_E_MAX_S },
        { L"Max Holds:",  &g.hEHolds, ID_E_HOLDS },   { L"Max Reactors:", &g.hEReact, ID_E_REACT },
        { L"Max Torpedoes:", &g.hETorps, ID_E_TORPS }, { L"Jumps Per Day:", &g.hEJumps, ID_E_JUMPS },
        { L"Ship Odds (i16):", &g.hEOdds, ID_E_ODDS }, { L"Intelligence:", &g.hEIntel, ID_E_INTEL },
        { L"Attitude (50=avg):", &g.hEAtt, ID_E_ATT }, { L"Gift Item # (0..40):", &g.hEGift, ID_E_GIFT },
    };
    for (int i = 0; i < 14; i++) {
        int lx = (i%2)?404:8, ly = y + (i/2)*34;
        make_ctrl(L"STATIC", enums[i].l, SS_LEFT, 0, lx, ly+3, 165, 20, g.hESubStats, 0, g.font_ui);
        *enums[i].h = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, lx+170, ly, 180, 22, g.hESubStats, enums[i].id, g.font_mono);
    }

    static const wchar_t *edl[5] = { L"Boast (max 160):", L"Friend (max 160):", L"Under Fire (max 160):", L"Run (max 160):", L"Running (max 160):" };
    y = 10;
    for (int i = 0; i < 5; i++) {
        make_ctrl(L"STATIC", edl[i], SS_LEFT, 0, 8, y, 220, 18, g.hESubText, 0, g.font_bold);
        g.hETxt[i] = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 8, y+20, 768, 24, g.hESubText, ID_E_TXT_0+i, g.font_mono);
        y += 54;
    }
    make_ctrl(L"STATIC", L"DOS Color Preview (first 3 lines):", SS_LEFT, 0, 8, y+4, 240, 18, g.hESubText, 0, g.font_ui);
    g.hEPreview = CreateWindowExW(WS_EX_CLIENTEDGE, L"TeosPreview", L"", WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS, 8, y+26, 768, 100, g.hESubText, (HMENU)(INT_PTR)ID_E_PREVIEW, GetModuleHandleW(NULL), NULL);
    g.hEColorBar = teos_create_color_bar(g.hESubText);
    g.hETextBody = make_panel(g.hESubText, 0, 0, 760, 320, 1);
    SetWindowPos(g.hESubTab, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);

    /* ================= TAB 3: PLAYERS (trader.dat) ================= */
    HWND pt = g.hPanes[3];
    g.hTSidebar = CreateWindowExW(0, L"TeosSidebar", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                  0, 0, 240, 560, pt, NULL, GetModuleHandleW(NULL), NULL);
    g.hTSideLbl = make_ctrl(L"STATIC", L"RECORD INDEX", SS_LEFT, 0, 8, 6, 180, 14, g.hTSidebar, 0, g.font_caption);
    g.hTList = make_ctrl(L"LISTBOX", L"", LBS_NOTIFY|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS,
                         0, 0, 0, 228, 520, g.hTSidebar, ID_T_LIST, g.font_mono);
    g.hTHeader = teos_create_header(pt, L"No player selected");
    make_ctrl(L"BUTTON", L"Apply Changes", BS_PUSHBUTTON, 0, 848, 0, 110, 26, pt, ID_T_APPLY, g.font_ui);
    make_ctrl(L"BUTTON", L"Revert",        BS_PUSHBUTTON, 0, 964, 0,  96, 26, pt, ID_T_REVERT, g.font_ui);

    g.hTSubTab = make_ctrl(WC_TABCONTROLW, L"", WS_CLIPSIBLINGS, 0, 0, 0, 0, 0, pt, ID_T_SUBTAB, g.font_ui);
    ti.pszText = L"Profile & Stats"; TabCtrl_InsertItem(g.hTSubTab, 0, &ti);
    ti.pszText = L"Ship & Cargo";    TabCtrl_InsertItem(g.hTSubTab, 1, &ti);
    make_ctrl(L"BUTTON", L"Profile and Stats", BS_OWNERDRAW, 0, 0, 0, 10, 10, pt, ID_TSUB_BTN0, g.font_ui);
    make_ctrl(L"BUTTON", L"Ship and Cargo", BS_OWNERDRAW, 0, 0, 0, 10, 10, pt, ID_TSUB_BTN1, g.font_ui);
    ShowWindow(g.hTSubTab, SW_HIDE);
    g.hTSubProf = make_panel(pt, 262, 62, 790, 512, 1);
    g.hTSubShip = make_panel(pt, 262, 62, 790, 512, 0);

    y = 10;
    make_ctrl(L"STATIC", L"Player Handle (25):", SS_LEFT, 0, 8, y+3, 140, 20, g.hTSubProf, 0, g.font_ui);
    g.hTName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 152, y, 220, 22, g.hTSubProf, ID_T_NAME, g.font_mono);
    make_ctrl(L"STATIC", L"Real Name (25):", SS_LEFT, 0, 396, y+3, 120, 20, g.hTSubProf, 0, g.font_ui);
    g.hTRealName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 520, y, 220, 22, g.hTSubProf, ID_T_REALNAME, g.font_mono); y += 32;

    make_ctrl(L"STATIC", L"Organization:", SS_LEFT, 0, 8, y+3, 140, 20, g.hTSubProf, 0, g.font_ui);
    g.hTOrg = make_ctrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP, 0, 152, y, 220, 110, g.hTSubProf, ID_T_ORG, g.font_ui);
    SendMessageW(g.hTOrg, CB_ADDSTRING, 0, (LPARAM)L"0 - None");
    SendMessageW(g.hTOrg, CB_ADDSTRING, 0, (LPARAM)L"1 - The Alliance");
    SendMessageW(g.hTOrg, CB_ADDSTRING, 0, (LPARAM)L"2 - Maraken");
    g.hTGenderM = make_ctrl(L"BUTTON", L"Male",   BS_AUTORADIOBUTTON|WS_GROUP, 0, 396, y+2, 65, 20, g.hTSubProf, ID_T_GENDER_M, g.font_ui);
    g.hTGenderF = make_ctrl(L"BUTTON", L"Female", BS_AUTORADIOBUTTON,          0, 466, y+2, 75, 20, g.hTSubProf, ID_T_GENDER_F, g.font_ui); y += 32;

    g.hTCloak = make_ctrl(L"BUTTON", L"Cloaked",        BS_AUTOCHECKBOX, 0,   8, y, 120, 20, g.hTSubProf, ID_T_CLOAK, g.font_ui);
    g.hTBlown = make_ctrl(L"BUTTON", L"Blown Up",       BS_AUTOCHECKBOX, 0, 152, y, 120, 20, g.hTSubProf, ID_T_BLOWN, g.font_ui);
    g.hTDel   = make_ctrl(L"BUTTON", L"Player Deleted", BS_AUTOCHECKBOX, 0, 296, y, 150, 20, g.hTSubProf, ID_T_DELETED, g.font_ui); y += 34;

    struct { const wchar_t *l; HWND *h; int id; } tnums[10] = {
        { L"Current Planet #:", &g.hTPlanet, ID_T_PLANET }, { L"Experience:",    &g.hTExp, ID_T_EXP },
        { L"Space Bucks:",      &g.hTBucks, ID_T_BUCKS },   { L"Bank Bucks:",    &g.hTBank, ID_T_BANK },
        { L"Hyper Power:",      &g.hTHyper, ID_T_HYPER },   { L"Fighters:",      &g.hTFight, ID_T_FIGHT },
        { L"Shields:",          &g.hTShield, ID_T_SHIELD }, { L"Alliance Kills:",&g.hTAKills, ID_T_AKILLS },
        { L"Maraken Kills:",    &g.hTMKills, ID_T_MKILLS }, { L"Neutral Kills:", &g.hTNKills, ID_T_NKILLS },
    };
    for (int i = 0; i < 10; i++) {
        int lx = (i%2)?396:8, ly = y + (i/2)*34;
        make_ctrl(L"STATIC", tnums[i].l, SS_LEFT, 0, lx, ly+3, 145, 20, g.hTSubProf, 0, g.font_ui);
        *tnums[i].h = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, lx+150, ly, 185, 22, g.hTSubProf, tnums[i].id, g.font_mono);
    }

    y = 8;
    make_ctrl(L"STATIC", L"Ship Name (25):",  SS_LEFT, 0,   8, y+3, 120, 20, g.hTSubShip, 0, g.font_ui);
    g.hTShipName = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 132, y, 230, 22, g.hTSubShip, ID_T_SHIPNAME, g.font_mono);
    make_ctrl(L"STATIC", L"Ship Model (30):", SS_LEFT, 0, 384, y+3, 120, 20, g.hTSubShip, 0, g.font_ui);
    g.hTModel = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 508, y, 260, 22, g.hTSubShip, ID_T_MODEL, g.font_mono); y += 30;
    make_ctrl(L"STATIC", L"Ship Symbol (8):", SS_LEFT, 0,   8, y+3, 120, 20, g.hTSubShip, 0, g.font_ui);
    g.hTSym = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 132, y, 140, 22, g.hTSubShip, ID_T_SYM, g.font_mono);
    make_ctrl(L"STATIC", L"Ship Odds (i16):", SS_LEFT, 0, 384, y+3, 120, 20, g.hTSubShip, 0, g.font_ui);
    g.hTOdds = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 508, y, 120, 22, g.hTSubShip, ID_T_ODDS, g.font_mono); y += 30;

    struct { const wchar_t *l; HWND *h; int id; } tsnums[6] = {
        { L"Max Fighters:", &g.hTMaxF, ID_T_MAX_F }, { L"Max Shields:",  &g.hTMaxS, ID_T_MAX_S },
        { L"Max Holds:",    &g.hTMaxH, ID_T_MAX_H }, { L"Max Reactors:", &g.hTMaxR, ID_T_MAX_R },
        { L"Max Torpedoes:",&g.hTMaxT, ID_T_MAX_T }, { L"Jumps/Day:",    &g.hTJumps, ID_T_JUMPS },
    };
    for (int i = 0; i < 6; i++) {
        int lx = (i%2)?384:8, ly = y + (i/2)*28;
        make_ctrl(L"STATIC", tsnums[i].l, SS_LEFT, 0, lx, ly+3, 120, 20, g.hTSubShip, 0, g.font_ui);
        *tsnums[i].h = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, lx+124, ly, 160, 22, g.hTSubShip, tsnums[i].id, g.font_mono);
    }
    y += 92;
    g.hTCargoLV = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,
                                  8, y, 764, 300, g.hTSubShip, (HMENU)(INT_PTR)ID_T_CARGO_LV, GetModuleHandleW(NULL), NULL);
    SendMessageW(g.hTCargoLV, WM_SETFONT, (WPARAM)g.font_mono, TRUE);
    ListView_SetExtendedListViewStyle(g.hTCargoLV, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const wchar_t *tc[3] = { L"#", L"Cargo Item (game.dat)", L"Quantity (int16)" };
    int tw[3] = { 48, 380, 150 };
    for (int c = 0; c < 3; c++) { LVCOLUMNW lvc = {0}; lvc.mask = LVCF_TEXT|LVCF_WIDTH; lvc.pszText = (LPWSTR)tc[c]; lvc.cx = tw[c]; ListView_InsertColumn(g.hTCargoLV, c, &lvc); }
    g.hTCargoLbl = make_ctrl(L"STATIC", L"Select cargo item above:", SS_LEFT, 0, 8, y+308, 340, 20, g.hTSubShip, 0, g.font_ui);
    make_ctrl(L"STATIC", L"Qty:", SS_LEFT, 0, 360, y+308, 40, 20, g.hTSubShip, 0, g.font_ui);
    g.hTCargoQty = make_ctrl(L"EDIT", L"0", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 404, y+305, 90, 22, g.hTSubShip, ID_T_CARGO_QTY, g.font_mono);
    make_ctrl(L"BUTTON", L"Update Qty", BS_PUSHBUTTON, 0, 502, y+304, 100, 24, g.hTSubShip, ID_T_CARGO_SET, g.font_ui);
    SetWindowPos(g.hTSubTab, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);

    /* ================= TAB 4: ITEMS / GAME CONFIG (game.dat) ================= */
    HWND pi = g.hPanes[4];
    g.hISubTab = make_ctrl(WC_TABCONTROLW, L"", WS_CLIPSIBLINGS, 0, 0, 0, 0, 0, pi, ID_I_SUBTAB, g.font_ui);
    TCITEMW iti = {0}; iti.mask = TCIF_TEXT;
    iti.pszText = L"Commodities (0x0294)";
    TabCtrl_InsertItem(g.hISubTab, 0, &iti);
    iti.pszText = L"Game Config (header)";
    TabCtrl_InsertItem(g.hISubTab, 1, &iti);
    make_ctrl(L"BUTTON", L"Commodities", BS_OWNERDRAW, 0, 0, 0, 10, 10, pi, ID_ISUB_BTN0, g.font_ui);
    make_ctrl(L"BUTTON", L"Game Config", BS_OWNERDRAW, 0, 0, 0, 10, 10, pi, ID_ISUB_BTN1, g.font_ui);
    ShowWindow(g.hISubTab, SW_HIDE);
    g.hISubItems = make_panel(pi, 0, 28, 1060, 552, 1);
    g.hISubConfig = make_panel(pi, 0, 28, 1060, 552, 0);

    HWND ii = g.hISubItems;
    g.hILV = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,
                             0, 0, 1044, 410, ii, (HMENU)(INT_PTR)ID_I_LV, GetModuleHandleW(NULL), NULL);
    SendMessageW(g.hILV, WM_SETFONT, (WPARAM)g.font_mono, TRUE);
    ListView_SetExtendedListViewStyle(g.hILV, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const wchar_t *ic[4] = { L"#", L"Item Name (max 25)", L"Base Price (int32)", L"Max Holdable (0 = No Max)" };
    int iw[4] = { 50, 360, 180, 220 };
    for (int c = 0; c < 4; c++) { LVCOLUMNW lvc = {0}; lvc.mask = LVCF_TEXT|LVCF_WIDTH; lvc.pszText = (LPWSTR)ic[c]; lvc.cx = iw[c]; ListView_InsertColumn(g.hILV, c, &lvc); }

    g.hILbl = make_ctrl(L"STATIC", L"Editing Item Slot #1 (game.dat):", SS_LEFT, 0, 14, 426, 360, 20, ii, 0, g.font_bold);
    make_ctrl(L"STATIC", L"Name (max 25):", SS_LEFT, 0, 14, 456, 110, 20, ii, 0, g.font_ui);
    g.hIName  = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 128, 453, 260, 22, ii, ID_I_NAME, g.font_mono);
    make_ctrl(L"STATIC", L"Base Price:", SS_LEFT, 0, 404, 456, 78, 20, ii, 0, g.font_ui);
    g.hIPrice = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 486, 453, 130, 22, ii, ID_I_PRICE, g.font_mono);
    make_ctrl(L"STATIC", L"Max Hold:", SS_LEFT, 0, 632, 456, 72, 20, ii, 0, g.font_ui);
    g.hIMax   = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 708, 453, 130, 22, ii, ID_I_MAX, g.font_mono);
    make_ctrl(L"BUTTON", L"Update Item", BS_PUSHBUTTON, 0, 14,  492, 120, 28, ii, ID_I_UPDATE, g.font_ui);
    make_ctrl(L"BUTTON", L"Clear Slot",  BS_PUSHBUTTON, 0, 144, 492, 110, 28, ii, ID_I_CLEAR, g.font_ui);
    make_ctrl(L"BUTTON", L"40-Item Commodity Table", BS_GROUPBOX, 0, 0, 408, 1044, 132, ii, 0, g.font_bold);

    HWND gc = g.hISubConfig;
    make_ctrl(L"STATIC", L"TEOS CONFIGURE fields (plancfg.exe game.dat header). Bytes 0x030-0x293 between strings and the item table are left untouched.",
              SS_LEFT, 0, 8, 6, 1020, 36, gc, 0, g.font_ui);
    int gy = 46;
    for (int i = 0; i < GAME_HDR_I32_COUNT; i++) {
        int lx = (i % 2) ? 532 : 8, ly = gy + (i / 2) * 30;
        make_ctrl(L"STATIC", GAME_CFG_FIELDS[i].label, SS_LEFT, 0, lx, ly + 2, 310, 18, gc, 0, g.font_ui);
        g.hGCfgNum[i] = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, lx + 316, ly,
                                  180, 22, gc, ID_G_CFG_BASE + i, g.font_mono);
    }
    gy += (GAME_HDR_I32_COUNT / 2) * 30 + 12;
    make_ctrl(L"STATIC", L"ANSI score path (0xD8, max 63):", SS_LEFT, 0, 8, gy + 2, 220, 18, gc, 0, g.font_ui);
    g.hGCfgAnsi = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 232, gy, 320, 22, gc, ID_G_STR_ANS, g.font_mono);
    gy += 30;
    make_ctrl(L"STATIC", L"ASCII score path (0x114, max 55):", SS_LEFT, 0, 8, gy + 2, 220, 18, gc, 0, g.font_ui);
    g.hGCfgAscii = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 232, gy, 320, 22, gc, ID_G_STR_ASC, g.font_mono);
    gy += 30;
    make_ctrl(L"STATIC", L"BBS name (0x151, max 62):", SS_LEFT, 0, 8, gy + 2, 220, 18, gc, 0, g.font_ui);
    g.hGCfgBbs = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 232, gy, 320, 22, gc, ID_G_STR_BBS, g.font_mono);
    gy += 30;
    make_ctrl(L"STATIC", L"Sysop name (0x193, max 62):", SS_LEFT, 0, 8, gy + 2, 220, 18, gc, 0, g.font_ui);
    g.hGCfgSysop = make_ctrl(L"EDIT", L"", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 232, gy, 320, 22, gc, ID_G_STR_SYSOP, g.font_mono);
    make_ctrl(L"BUTTON", L"Apply Game Config", BS_PUSHBUTTON, 0, 570, gy - 2, 150, 26, gc, ID_G_CFG_APPLY, g.font_ui);
    SetWindowPos(g.hISubTab, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);

    /* ================= TAB 5: TIME (time.dat) ================= */
    HWND ptm = g.hPanes[5];
    make_ctrl(L"STATIC", L"Current Game Day (time.dat):", SS_LEFT, 0, 20, 44, 200, 20, ptm, 0, g.font_ui);
    g.hTmDay = make_ctrl(L"EDIT", L"1", ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP, 0, 226, 41, 120, 24, ptm, ID_TM_DAY, g.font_mono);
    make_ctrl(L"BUTTON", L"Save time.dat", BS_PUSHBUTTON, 0, 360, 40, 120, 26, ptm, ID_TM_SAVE, g.font_ui);
    g.hTmInfo = make_ctrl(L"STATIC", L"", SS_LEFT, 0, 20, 84, 600, 20, ptm, 0, g.font_ui);
    make_ctrl(L"STATIC", L"time.dat stores the current TEOS day number as ASCII text followed by CRLF (e.g. '2\\r\\n').",
              SS_LEFT, 0, 20, 112, 700, 20, ptm, 0, g.font_ui);
    make_ctrl(L"BUTTON", L"Game Day / Maintenance Clock (time.dat)", BS_GROUPBOX, 0, 6, 12, 760, 140, ptm, 0, g.font_bold);

    {
        HWND keep[] = { g.hPPreview, g.hPColorBar, g.hPGenBody };
        HWND c = g.hPSubGen ? GetWindow(g.hPSubGen, GW_CHILD) : NULL;
        while (c) {
            HWND next = GetWindow(c, GW_HWNDNEXT);
            int skip = 0;
            for (int i = 0; i < 3; i++) if (c == keep[i]) skip = 1;
            if (!skip && g.hPGenBody) SetParent(c, g.hPGenBody);
            c = next;
        }
    }
    {
        HWND keep[] = { g.hEPreview, g.hEColorBar, g.hETextBody };
        HWND c = g.hESubText ? GetWindow(g.hESubText, GW_CHILD) : NULL;
        while (c) {
            HWND next = GetWindow(c, GW_HWNDNEXT);
            int skip = 0;
            for (int i = 0; i < 3; i++) if (c == keep[i]) skip = 1;
            if (!skip && g.hETextBody) SetParent(c, g.hETextBody);
            c = next;
        }
    }
    {
        HWND pane = g.hPanes[1];
        HWND c = pane ? GetWindow(pane, GW_CHILD) : NULL;
        while (c) {
            HWND next = GetWindow(c, GW_HWNDNEXT);
            if (c != g.hSForm && c != g.hSColorBar && c != g.hSHeader && c != g.hSSidebar && g.hSForm) {
                int id = GetDlgCtrlID(c);
                if (id != ID_S_APPLY && id != ID_S_REVERT && id != ID_S_ADD && id != ID_S_UP && id != ID_S_DOWN) {
                    RECT r;
                    GetWindowRect(c, &r);
                    MapWindowPoints(NULL, pane, (POINT *)&r, 2);
                    if (r.left >= 240) SetParent(c, g.hSForm);
                }
            }
            c = next;
        }
    }

    layout_status_parts();
    layout_chrome(hwnd);
    layout_main_tab_panes(hwnd);
    layout_tab_contents();
    teos_sink_groupboxes(hwnd);
    teos_theme_tab_control(g.hMainTab);
    teos_theme_tab_control(g.hPSubTab);
    teos_theme_tab_control(g.hESubTab);
    teos_theme_tab_control(g.hTSubTab);
    teos_theme_tab_control(g.hISubTab);
    teos_theme_apply(hwnd);
    teos_arm_index_list(g.hPList);
    teos_arm_index_list(g.hSList);
    teos_arm_index_list(g.hEList);
    teos_arm_index_list(g.hTList);
    if (g.hDirLabel) SetWindowSubclass(g.hDirLabel, teos_clipped_label_proc, 9, 0);
    if (g.hAppSubtitle) SetWindowSubclass(g.hAppSubtitle, teos_clipped_label_proc, 10, 0);
    teos_apply_text_limits();
    set_status(L"Ready");
}

/* ------------------------------------------------------------------------- */
/* Main Window Procedure                                                     */
/* ------------------------------------------------------------------------- */

static int confirm_discard(void) {
    if (!any_dirty()) return 1;
    return MessageBoxW(g.hwnd, L"You have unsaved changes. Discard them?",
                       L"Unsaved Changes", MB_YESNO | MB_ICONWARNING) == IDYES;
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            g.hwnd = hwnd;
            build_ui(hwnd);
            switch_main_tab(0);
            return 0;

        case WM_ERASEBKGND:
            if (g_th.br_window) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                FillRect((HDC)wp, &rc, g_th.br_window);
                return 1;
            }
            break;

        case WM_DRAWITEM: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
            if (teos_handle_draw_item(dis)) return TRUE;
            break;
        }

        case WM_GETMINMAXINFO: {
            MINMAXINFO *mi = (MINMAXINFO *)lp;
            mi->ptMinTrackSize.x = 1180;
            mi->ptMinTrackSize.y = 760;
            return 0;
        }

        case WM_MOUSEWHEEL: {
            POINT pt;
            GetCursorPos(&pt);
            HWND h = WindowFromPoint(pt);
            while (h && h != hwnd) {
                if (GetPropW(h, L"TeosContent")) {
                    int delta = GET_WHEEL_DELTA_WPARAM(wp);
                    teos_scroll_code(h, delta > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
                    return 0;
                }
                h = GetParent(h);
            }
            break;
        }

        case WM_SIZE: {
            if (wp == SIZE_MINIMIZED) return 0;
            SendMessageW(g.hStatus, WM_SIZE, 0, 0);
            layout_status_parts();
            layout_chrome(hwnd);
            layout_main_tab_panes(hwnd);
            layout_tab_contents();
            int sel = g.hMainTab ? TabCtrl_GetCurSel(g.hMainTab) : 0;
            if (sel >= 0) switch_main_tab(sel);
            return 0;
        }

        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORDLG: {
            LRESULT r = teos_handle_ctlcolor((HWND)lp, (HDC)wp, msg);
            if (r) return r;
            break;
        }

        case WM_NOTIFY: {
            NMHDR *nm = (NMHDR *)lp;
            if (nm->code == NM_CUSTOMDRAW &&
                (nm->idFrom == ID_MAIN_TAB || nm->idFrom == ID_P_SUBTAB || nm->idFrom == ID_E_SUBTAB ||
                 nm->idFrom == ID_T_SUBTAB || nm->idFrom == ID_I_SUBTAB)) {
                LRESULT cd = teos_handle_tab_customdraw(nm);
                if (cd != CDRF_DODEFAULT) return cd;
            }
            if (nm->idFrom == ID_MAIN_TAB && nm->code == TCN_SELCHANGE) {
                switch_main_tab(TabCtrl_GetCurSel(g.hMainTab));
                return 0;
            }
            if (nm->idFrom == ID_P_SUBTAB && nm->code == TCN_SELCHANGE) {
                int s = TabCtrl_GetCurSel(g.hPSubTab);
                HWND subs[3] = { g.hPSubGen, g.hPSubAttr, g.hPSubRates };
                for (int i = 0; i < 3; i++) ShowWindow(subs[i], i == s ? SW_SHOW : SW_HIDE);
                if (s >= 0 && s < 3) RedrawWindow(subs[s], NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
                return 0;
            }
            if (nm->idFrom == ID_E_SUBTAB && nm->code == TCN_SELCHANGE) {
                int s = TabCtrl_GetCurSel(g.hESubTab);
                HWND subs[2] = { g.hESubStats, g.hESubText };
                for (int i = 0; i < 2; i++) ShowWindow(subs[i], i == s ? SW_SHOW : SW_HIDE);
                if (s >= 0 && s < 2) RedrawWindow(subs[s], NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
                return 0;
            }
            if (nm->idFrom == ID_T_SUBTAB && nm->code == TCN_SELCHANGE) {
                int s = TabCtrl_GetCurSel(g.hTSubTab);
                HWND subs[2] = { g.hTSubProf, g.hTSubShip };
                for (int i = 0; i < 2; i++) ShowWindow(subs[i], i == s ? SW_SHOW : SW_HIDE);
                if (s >= 0 && s < 2) RedrawWindow(subs[s], NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
                return 0;
            }
            if (nm->idFrom == ID_I_SUBTAB && nm->code == TCN_SELCHANGE) {
                int new_s = TabCtrl_GetCurSel(g.hISubTab);
                if (new_s < 0 || new_s > 1) return 0;
                if (new_s != g.game_subtab) {
                    if (g.game_subtab == 1) {
                        if (!commit_game_config_form(0)) {
                            TabCtrl_SetCurSel(g.hISubTab, 1);
                            return 0;
                        }
                    } else if (g.game_subtab == 0) {
                        if (!commit_item_form(0, 0)) {
                            TabCtrl_SetCurSel(g.hISubTab, 0);
                            return 0;
                        }
                    }
                    g.game_subtab = new_s;
                }
                HWND isubs[2] = { g.hISubItems, g.hISubConfig };
                for (int i = 0; i < 2; i++) ShowWindow(isubs[i], i == new_s ? SW_SHOW : SW_HIDE);
                if (new_s == 1) load_game_config_form();
                RedrawWindow(isubs[new_s], NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
                return 0;
            }
            if (nm->idFrom == ID_P_RATES_LV && nm->code == LVN_ITEMCHANGED) {
                NMLISTVIEW *lv = (NMLISTVIEW *)lp;
                if ((lv->uNewState & LVIS_SELECTED) && lv->iItem >= 0 && lv->iItem < g.rate_row_count) {
                    int ii = g.rate_row_to_item[lv->iItem]; g.sel_rate_item = ii;
                    wchar_t lbl[96];
                    swprintf(lbl, 96, L"Editing #%d: %s", ii+1, g.items[ii].is_used ? g.items[ii].name : L"(Unused)");
                    SetWindowTextW(g.hPRatesItemLbl, lbl);
                    teos_put_num(g.hPRatesEdit, read_i16(g.planets[g.sel_planet].raw, TRADE_RATES_BASE + (size_t)ii*2), 0);
                }
                return 0;
            }
            if (nm->idFrom == ID_T_CARGO_LV && nm->code == LVN_ITEMCHANGED) {
                NMLISTVIEW *lv = (NMLISTVIEW *)lp;
                if ((lv->uNewState & LVIS_SELECTED) && lv->iItem >= 0 && lv->iItem < GAME_ITEM_COUNT && g.sel_trader >= 0) {
                    int ii = lv->iItem; g.sel_cargo_item = ii;
                    wchar_t lbl[96];
                    swprintf(lbl, 96, L"Cargo #%d: %s", ii+1, g.items[ii].is_used ? g.items[ii].name : L"(Unused)");
                    SetWindowTextW(g.hTCargoLbl, lbl);
                    teos_put_num(g.hTCargoQty, read_i16(g.traders[g.sel_trader].raw, 0x01F7 + (size_t)ii*2), 0);
                }
                return 0;
            }
            if (nm->idFrom == ID_I_LV && nm->code == LVN_ITEMCHANGED) {
                NMLISTVIEW *lv = (NMLISTVIEW *)lp;
                if ((lv->uNewState & LVIS_SELECTED) && lv->iItem >= 0 && lv->iItem < GAME_ITEM_COUNT) {
                    int next = lv->iItem;
                    if (next != g.sel_item && !commit_item_form(0, 0)) {
                        g.suppress_notify = 1;
                        ListView_SetItemState(g.hILV, g.sel_item, LVIS_SELECTED, LVIS_SELECTED);
                        g.suppress_notify = 0;
                        return 0;
                    }
                    load_item_form(next);
                }
                return 0;
            }
            break;
        }

        case WM_COMMAND: {
            int id = LOWORD(wp), code = HIWORD(wp);

            /* Top toolbar */
            if (id == ID_BTN_OPEN) {
                if (!confirm_discard()) return 0;
                BROWSEINFOW bi = {0}; bi.hwndOwner = hwnd;
                bi.lpszTitle = L"Select Planets:TEOS data folder";
                bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
                PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
                if (pidl) { wchar_t p[MAX_PATH]; if (SHGetPathFromIDListW(pidl, p)) load_directory(p); CoTaskMemFree(pidl); }
                return 0;
            }
            if (id == ID_BTN_RELOAD)     { if (confirm_discard()) load_directory(g.data_dir); return 0; }
            if (id == ID_BTN_SAVE_CUR)   { save_file_by_tab(TabCtrl_GetCurSel(g.hMainTab)); return 0; }
            if (id == ID_BTN_SAVE_ALL)   { action_save_all(); return 0; }
            if (id == ID_BTN_BACKUP)     { action_backup_now(); return 0; }
            if (id == ID_BTN_COLOR_EDIT) { open_color_editor(g.hLastColorEdit, g.lastColorMax, g.lastColorLabel); return 0; }
            if (id == ID_BTN_PATCH_DOS)  { action_patch_dos_exes(); return 0; }
            if (id >= ID_NAV_BASE && id < ID_NAV_BASE + 6) {
                int idx = id - ID_NAV_BASE;
                TabCtrl_SetCurSel(g.hMainTab, idx);
                switch_main_tab(idx);
                return 0;
            }
            if (id >= ID_PSUB_BTN0 && id <= ID_PSUB_BTN2) { activate_subtab(g.hPSubTab, id - ID_PSUB_BTN0); return 0; }
            if (id >= ID_ESUB_BTN0 && id <= ID_ESUB_BTN1) { activate_subtab(g.hESubTab, id - ID_ESUB_BTN0); return 0; }
            if (id >= ID_TSUB_BTN0 && id <= ID_TSUB_BTN1) { activate_subtab(g.hTSubTab, id - ID_TSUB_BTN0); return 0; }
            if (id >= ID_ISUB_BTN0 && id <= ID_ISUB_BTN1) { activate_subtab(g.hISubTab, id - ID_ISUB_BTN0); return 0; }
            if (id == ID_CHK_USNUM) {
                HWND chk = GetDlgItem(g.hNav, ID_CHK_USNUM);
                g_us_numbers = (SendMessageW(chk, BM_GETCHECK, 0, 0) == BST_CHECKED);
                teos_refresh_numbers();
                return 0;
            }
            if (id == ID_BTN_THEME) {
                HWND tb = GetDlgItem(g.hNav, ID_BTN_THEME);
                teos_theme_toggle(hwnd, tb);
                teos_theme_register_tabs();
                if (g.hPHeader) InvalidateRect(g.hPHeader, NULL, TRUE);
                if (g.hSHeader) InvalidateRect(g.hSHeader, NULL, TRUE);
                if (g.hEHeader) InvalidateRect(g.hEHeader, NULL, TRUE);
                if (g.hTHeader) InvalidateRect(g.hTHeader, NULL, TRUE);
                return 0;
            }

            /* Track last focused color-capable EDIT control */
            if (code == EN_SETFOCUS) {
                struct { int id; HWND hwnd; int maxb; const wchar_t *lbl; } cmap[] = {
                    { ID_P_NAME,         g.hPName,        50,  L"Planet Name" },
                    { ID_P_TC_NAME,      g.hPTcName,      40,  L"Trading Center Name" },
                    { ID_P_TRADER_NAME,  g.hPTraderName,  40,  L"Trader Name" },
                    { ID_P_TRADER_LOOKS, g.hPTraderLooks, 120, L"Trader Looks" },
                    { ID_P_DESC_0,       g.hPDesc[0],     130, L"Planet Desc Line 1" },
                    { ID_P_DESC_1,       g.hPDesc[1],     130, L"Planet Desc Line 2" },
                    { ID_P_DESC_2,       g.hPDesc[2],     130, L"Planet Desc Line 3" },
                    { ID_P_DESC_3,       g.hPDesc[3],     130, L"Planet Desc Line 4" },
                    { ID_P_DESC_4,       g.hPDesc[4],     130, L"Planet Desc Line 5" },
                    { ID_P_TCDESC_0,     g.hPTcDesc[0],   100, L"Trade Center Desc Line 1" },
                    { ID_P_TCDESC_1,     g.hPTcDesc[1],   100, L"Trade Center Desc Line 2" },
                    { ID_S_MODEL,        g.hSModel,       30,  L"Ship Model" },
                    { ID_S_LOOKS,        g.hSLooks,        8,  L"Ship Looks Like" },
                    { ID_E_NAME,         g.hEName,        30,  L"NPC Name" },
                    { ID_E_SHIPNAME,     g.hEShipName,    30,  L"NPC Ship Name" },
                    { ID_E_MODEL,        g.hEModel,       30,  L"NPC Ship Model" },
                    { ID_E_TXT_0,        g.hETxt[0],     160,  L"NPC Boast" },
                    { ID_E_TXT_1,        g.hETxt[1],     160,  L"NPC Friend" },
                    { ID_E_TXT_2,        g.hETxt[2],     160,  L"NPC Under Fire" },
                    { ID_E_TXT_3,        g.hETxt[3],     160,  L"NPC Run" },
                    { ID_E_TXT_4,        g.hETxt[4],     160,  L"NPC Running" },
                    { ID_T_NAME,         g.hTName,        25,  L"Player Handle" },
                    { ID_T_SHIPNAME,     g.hTShipName,    25,  L"Player Ship Name" },
                    { ID_T_MODEL,        g.hTModel,       30,  L"Player Ship Model" },
                    { ID_T_SYM,          g.hTSym,          8,  L"Player Ship Symbol" },
                };
                for (size_t i = 0; i < sizeof(cmap)/sizeof(cmap[0]); i++) {
                    if (cmap[i].id == id) {
                        g.hLastColorEdit = cmap[i].hwnd;
                        g.lastColorMax = cmap[i].maxb;
                        wcsncpy(g.lastColorLabel, cmap[i].lbl, 63);
                        g.lastColorLabel[63] = L'\0';
                        break;
                    }
                }
            }

            /* Planets */
            if (id == ID_P_LIST && code == LBN_SELCHANGE) {
                int idx = (int)SendMessageW(g.hPList, LB_GETCURSEL, 0, 0);
                if (idx != LB_ERR && idx != g.sel_planet) {
                    if (!commit_planet_form(0)) { SendMessageW(g.hPList, LB_SETCURSEL, (WPARAM)g.sel_planet, 0); return 0; }
                    load_planet_form(idx);
                }
                return 0;
            }
            if (id == ID_P_ADD && g.has_planets && g.planet_count > 0 && commit_planet_form(0)) {
                if (g.planet_count >= g.planet_cap) {
                    g.planet_cap += 8; g.planets = (PlanetRec *)realloc(g.planets, (size_t)g.planet_cap * sizeof(PlanetRec));
                }
                g.planets[g.planet_count] = g.planets[0];
                wchar_t nm[64], err[128]; swprintf(nm, 64, L"`%%New Planet %d", g.planet_count + 1);
                write_pstr_w(g.planets[g.planet_count].raw, 0x0000, 50, nm, L"Name", err, 128);
                g.planets[g.planet_count].raw[0x0752] = 0;
                g.sel_planet = g.planet_count++; g.planets_dirty = 1;
                refresh_planet_list(); load_planet_form(g.sel_planet); update_tab_titles();
                return 0;
            }
            if (id == ID_P_SET_NONHQ_INDEP) { action_set_nonhq_independent(); return 0; }
            if (id == ID_P_APPLY)  { commit_planet_form(1); return 0; }
            if (id == ID_P_REVERT) { load_planet_form(g.sel_planet); return 0; }
            if (id == ID_P_OWN_ALLY || id == ID_P_OWN_MARAK || id == ID_P_OWN_INDEP || id == ID_P_OWN_PLAYER) {
                EnableWindow(g.hPOwnNum, id == ID_P_OWN_PLAYER); return 0;
            }
            if (id == ID_P_RATES_SHOWALL) { refresh_rates_lv(); return 0; }
            if (id == ID_P_RATES_SET && g.sel_planet >= 0) {
                wchar_t buf[64], err[256]; int64_t v = 0;
                GetWindowTextW(g.hPRatesEdit, buf, 64);
                if (!parse_int_range(buf, 0, 32767, &v, L"Trade Rate (%)", err, 256)) { MessageBoxW(hwnd, err, L"Error", MB_ICONERROR); return 0; }
                write_i16(g.planets[g.sel_planet].raw, TRADE_RATES_BASE + (size_t)g.sel_rate_item * 2, (int16_t)v);
                g.planets_dirty = 1; update_tab_titles(); refresh_rates_lv(); return 0;
            }
            if ((id == ID_P_RATES_ALL100 || id == ID_P_RATES_ALL0) && g.sel_planet >= 0) {
                int16_t val = (id == ID_P_RATES_ALL100) ? 100 : 0;
                int sa = (SendMessageW(g.hPRatesShowAll, BM_GETCHECK, 0, 0) == BST_CHECKED);
                for (int i = 0; i < GAME_ITEM_COUNT; i++) if (sa || g.items[i].is_used)
                    write_i16(g.planets[g.sel_planet].raw, TRADE_RATES_BASE + (size_t)i * 2, val);
                g.planets_dirty = 1; update_tab_titles(); refresh_rates_lv(); return 0;
            }
            if (!g.suppress_notify && code == EN_CHANGE &&
                (id == ID_P_NAME || id == ID_P_TC_NAME || id == ID_P_TRADER_NAME || id == ID_P_DESC_0 || id == ID_P_DESC_1)) {
                update_planet_preview(); return 0;
            }

            /* Ships */
            if (id == ID_S_LIST && code == LBN_SELCHANGE) {
                int idx = (int)SendMessageW(g.hSList, LB_GETCURSEL, 0, 0);
                if (idx != LB_ERR && idx != g.sel_ship) {
                    if (!commit_ship_form(0)) { SendMessageW(g.hSList, LB_SETCURSEL, (WPARAM)g.sel_ship, 0); return 0; }
                    load_ship_form(idx);
                }
                return 0;
            }
            if (id == ID_S_ADD && g.has_ships && g.ship_count > 0 && commit_ship_form(0)) {
                if (g.ship_count >= g.ship_cap) {
                    g.ship_cap += 8; g.ships = (ShipRec *)realloc(g.ships, (size_t)g.ship_cap * sizeof(ShipRec));
                }
                int tmpl = g.sel_ship >= 0 ? g.sel_ship : 0;
                g.ships[g.ship_count] = g.ships[tmpl];
                wchar_t nm[64], err[128]; swprintf(nm, 64, L"`%%New Ship %d", g.ship_count + 1);
                write_pstr_w(g.ships[g.ship_count].raw, 0x1D, 30, nm, L"Model", err, 128);
                g.sel_ship = g.ship_count++; g.ships_dirty = 1;
                refresh_ship_list(); load_ship_form(g.sel_ship); update_tab_titles();
                return 0;
            }
            if ((id == ID_S_UP || id == ID_S_DOWN) && g.sel_ship >= 0) {
                int tgt = g.sel_ship + (id == ID_S_UP ? -1 : 1);
                if (tgt >= 0 && tgt < g.ship_count && commit_ship_form(0)) {
                    if (MessageBoxW(hwnd, L"Swap ship slots? (game.dat/trader.dat reference ships by slot #)", L"Swap Ships", MB_YESNO|MB_ICONWARNING) == IDYES) {
                        ShipRec tmp = g.ships[g.sel_ship]; g.ships[g.sel_ship] = g.ships[tgt]; g.ships[tgt] = tmp;
                        g.sel_ship = tgt; g.ships_dirty = 1; refresh_ship_list(); load_ship_form(tgt); update_tab_titles();
                    }
                }
                return 0;
            }
            if (id == ID_S_APPLY)  { commit_ship_form(1); return 0; }
            if (id == ID_S_REVERT) { load_ship_form(g.sel_ship); return 0; }
            if (id == ID_S_ALL_NORMAL) { action_set_all_ships_avail(0, L"0 - All Factions (Normal)"); return 0; }
            if (id == ID_S_ALL_ALLY)   { action_set_all_ships_avail(1, L"1 - Alliance Members Only"); return 0; }
            if (id == ID_S_ALL_MARAK)  { action_set_all_ships_avail(2, L"2 - Maraken Only"); return 0; }
            if (id >= ID_S_GLYPH_BASE && id < ID_S_GLYPH_BASE + GLYPH_COUNT) {
                SendMessageW(g.hSLooks, EM_REPLACESEL, TRUE, (LPARAM)GLYPHS[id - ID_S_GLYPH_BASE]);
                SetFocus(g.hSLooks); update_ship_preview(); return 0;
            }
            if (!g.suppress_notify && code == EN_CHANGE && (id == ID_S_MODEL || id == ID_S_LOOKS)) {
                update_ship_preview(); return 0;
            }

            /* NPCs */
            if (id == ID_E_LIST && code == LBN_SELCHANGE) {
                int idx = (int)SendMessageW(g.hEList, LB_GETCURSEL, 0, 0);
                if (idx != LB_ERR && idx != g.sel_enemy) {
                    if (!commit_enemy_form(0)) { SendMessageW(g.hEList, LB_SETCURSEL, (WPARAM)g.sel_enemy, 0); return 0; }
                    load_enemy_form(idx);
                }
                return 0;
            }
            if (id == ID_E_ADD && g.has_enemies && g.enemy_count > 0 && commit_enemy_form(0)) {
                if (g.enemy_count >= g.enemy_cap) {
                    g.enemy_cap += 8; g.enemies = (EnemyRec *)realloc(g.enemies, (size_t)g.enemy_cap * sizeof(EnemyRec));
                }
                int tmpl = g.sel_enemy >= 0 ? g.sel_enemy : 0;
                g.enemies[g.enemy_count] = g.enemies[tmpl];
                wchar_t nm[64], err[128]; swprintf(nm, 64, L"New NPC %d", g.enemy_count + 1);
                write_pstr_w(g.enemies[g.enemy_count].raw, 0x0000, 30, nm, L"NPC Name", err, 128);
                g.sel_enemy = g.enemy_count++; g.enemies_dirty = 1;
                refresh_enemy_list(); load_enemy_form(g.sel_enemy); update_tab_titles();
                return 0;
            }
            if (id == ID_E_APPLY)  { commit_enemy_form(1); return 0; }
            if (id == ID_E_REVERT) { load_enemy_form(g.sel_enemy); return 0; }
            if (!g.suppress_notify && code == EN_CHANGE && (id == ID_E_TXT_0 || id == ID_E_TXT_1 || id == ID_E_TXT_2)) {
                update_enemy_preview(); return 0;
            }

            /* Players */
            if (id == ID_T_LIST && code == LBN_SELCHANGE) {
                int idx = (int)SendMessageW(g.hTList, LB_GETCURSEL, 0, 0);
                if (idx != LB_ERR && idx != g.sel_trader) {
                    if (!commit_trader_form(0)) { SendMessageW(g.hTList, LB_SETCURSEL, (WPARAM)g.sel_trader, 0); return 0; }
                    load_trader_form(idx);
                }
                return 0;
            }
            if (id == ID_T_APPLY)  { commit_trader_form(1); return 0; }
            if (id == ID_T_REVERT) { load_trader_form(g.sel_trader); return 0; }
            if (id == ID_T_CARGO_SET && g.sel_trader >= 0) {
                wchar_t buf[64], err[256]; int64_t v = 0;
                GetWindowTextW(g.hTCargoQty, buf, 64);
                if (!parse_int_range(buf, 0, 32767, &v, L"Cargo Qty", err, 256)) { MessageBoxW(hwnd, err, L"Error", MB_ICONERROR); return 0; }
                write_i16(g.traders[g.sel_trader].raw, 0x01F7 + (size_t)g.sel_cargo_item * 2, (int16_t)v);
                g.traders_dirty = 1; update_tab_titles(); refresh_trader_cargo_lv(); return 0;
            }

            /* Items */
            if (id == ID_I_UPDATE) { action_update_item(0); return 0; }
            if (id == ID_I_CLEAR)  { action_update_item(1); return 0; }
            if (id == ID_G_CFG_APPLY) { commit_game_config_form(1); return 0; }

            /* Time */
            if (!g.suppress_notify && code == EN_CHANGE && id == ID_TM_DAY) { g.time_dirty = 1; update_tab_titles(); return 0; }
            if (id == ID_TM_SAVE) { save_file_by_tab(5); return 0; }
            break;
        }

        case WM_CLOSE:
            if (confirm_discard()) DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            free(g.planets); free(g.ships); free(g.enemies); free(g.traders);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow) {
    (void)hPrev; (void)lpCmd;

    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv && argc >= 2 && wcscmp(argv[1], L"--selftest") == 0) {
        wchar_t sdir[MAX_PATH];
        if (argc >= 3) { wcsncpy(sdir, argv[2], MAX_PATH - 1); sdir[MAX_PATH - 1] = L'\0'; }
        else detect_default_dir(sdir, MAX_PATH);
        LocalFree(argv);
        return run_selftest_all(sdir);
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_WIN95_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSW wc = {0};
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, 0);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpfnWndProc = MainWndProc; wc.lpszClassName = L"TeosEditorMain"; RegisterClassW(&wc);
    wc.lpfnWndProc = PanelWndProc; wc.lpszClassName = L"TeosPanel"; RegisterClassW(&wc);
    wc.lpfnWndProc = ChromeWndProc; wc.lpszClassName = L"TeosChrome"; RegisterClassW(&wc);
    wc.lpfnWndProc = SidebarWndProc; wc.lpszClassName = L"TeosSidebar"; RegisterClassW(&wc);
    wc.lpfnWndProc = HeaderWndProc; wc.lpszClassName = L"TeosHeader"; RegisterClassW(&wc);
    wc.lpfnWndProc = NavWndProc; wc.lpszClassName = L"TeosNav"; RegisterClassW(&wc);
    wc.lpfnWndProc = ColorBarWndProc; wc.lpszClassName = L"TeosColorBar"; RegisterClassW(&wc);
    wc.lpfnWndProc = ColorDlgProc; wc.lpszClassName = L"TeosColorDlg"; RegisterClassW(&wc);
    wc.lpfnWndProc = PreviewWndProc; wc.lpszClassName = L"TeosPreview";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&wc);
    wc.lpfnWndProc = SplitWndProc; wc.lpszClassName = L"TeosSplit";
    wc.hbrBackground = NULL; wc.hCursor = LoadCursorW(NULL, IDC_SIZEWE); RegisterClassW(&wc);
    wc.lpfnWndProc = TipWndProc; wc.lpszClassName = L"TeosTip";
    wc.hbrBackground = NULL; wc.hCursor = LoadCursorW(NULL, IDC_ARROW); RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, L"TeosEditorMain", L"P:TEOS Config",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1440, 900,
        NULL, NULL, hInst, NULL);
    HICON icon_lg = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, 0);
    HICON icon_sm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, 0);
    if (icon_lg) SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)icon_lg);
    if (icon_sm) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)icon_sm);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    wchar_t start_dir[MAX_PATH];
    if (argv && argc >= 2) { wcsncpy(start_dir, argv[1], MAX_PATH - 1); start_dir[MAX_PATH - 1] = L'\0'; }
    else detect_default_dir(start_dir, MAX_PATH);
    if (argv) LocalFree(argv);
    load_directory(start_dir);

    ACCEL acc[9];
    acc[0] = (ACCEL){ FCONTROL | FVIRTKEY, 'O', ID_BTN_OPEN };
    acc[1] = (ACCEL){ FCONTROL | FVIRTKEY, 'S', ID_BTN_SAVE_CUR };
    acc[2] = (ACCEL){ FCONTROL | FSHIFT | FVIRTKEY, 'S', ID_BTN_SAVE_ALL };
    acc[3] = (ACCEL){ FCONTROL | FVIRTKEY, '1', ID_NAV_BASE + 0 };
    acc[4] = (ACCEL){ FCONTROL | FVIRTKEY, '2', ID_NAV_BASE + 1 };
    acc[5] = (ACCEL){ FCONTROL | FVIRTKEY, '3', ID_NAV_BASE + 2 };
    acc[6] = (ACCEL){ FCONTROL | FVIRTKEY, '4', ID_NAV_BASE + 3 };
    acc[7] = (ACCEL){ FCONTROL | FVIRTKEY, '5', ID_NAV_BASE + 4 };
    acc[8] = (ACCEL){ FCONTROL | FVIRTKEY, '6', ID_NAV_BASE + 5 };
    HACCEL hacc = CreateAcceleratorTableW(acc, 9);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (hacc && TranslateAcceleratorW(hwnd, hacc, &msg)) continue;
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (hacc) DestroyAcceleratorTable(hacc);
    CoUninitialize();
    return (int)msg.wParam;
}
