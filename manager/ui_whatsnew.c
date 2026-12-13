/*
 * Pantalla "Novedades" de Blue360 Ultimate (ver ui_whatsnew.h y docs/ACTUALIZACIONES.md).
 *
 * Diseno: fondo oscuro, azul electrico y verde Xbox; cabecera con version, canal, fecha y tamano;
 * hasta 3 tarjetas de destacados; lista desplazable por categorias (Nuevo, Mejorado, Corregido,
 * Problemas conocidos) y ayudas de botones abajo. Todo dentro del area segura del televisor
 * (margen de 64 x 36 sobre el lienzo virtual 1280 x 720 de ui_d3d9).
 */
#include "ui_whatsnew.h"
#include "ui_d3d9.h"
#include <stdio.h>
#include <string.h>

/* --- Paleta ------------------------------------------------------- */
#define WN_BG_TOP     0xFF0E1726u
#define WN_BG_BOT     0xFF05080Eu
#define WN_PANEL      0xFF131D2Eu
#define WN_PANEL_HI   0xFF1A2740u
#define WN_RULE       0x33FFFFFFu
#define WN_TEXT       0xFFF2F5F9u
#define WN_SUB        0xFF9DAABBu
#define WN_BLUE       0xFF2D8CFFu   /* azul electrico */
#define WN_GREEN      0xFF2FB63Au   /* verde Xbox */
#define WN_AMBER      0xFFF0A92Eu
#define WN_GRAY       0xFF7B8794u
#define WN_RED        0xFFD93838u

/* --- Area segura --------------------------------------------------- */
#define WN_SAFE_X     64.0f
#define WN_SAFE_Y     36.0f
#define WN_W          (UI_VIRTUAL_W - 2.0f * WN_SAFE_X)

/* --- Textos (es, en, pt) -------------------------------------------- */
enum {
    WS_KICKER = 0, WS_KICKER_INST, WS_STABLE, WS_BETA, WS_YOU_HAVE, WS_NEW_VER, WS_SIZE, WS_RESTART, WS_NO_RESTART,
    WS_CAT_NEW, WS_CAT_IMP, WS_CAT_FIX, WS_CAT_KNOWN, WS_UPDATE, WS_LATER, WS_HISTORY, WS_SKIP, WS_CONTINUE,
    WS_BACK, WS_NOTES, WS_HIST_TITLE, WS_HIST_EMPTY, WS_NOTES_EMPTY, WS_SCROLL, WS_COUNT
};
static const char* const k_str[WS_COUNT][3] = {
    { "NOVEDADES",                      "WHAT'S NEW",                   "NOVIDADES" },
    { "LO NUEVO EN ESTA VERSI\xC3\x93N", "NEW IN THIS VERSION",          "NOVIDADES DESTA VERS\xC3\x83O" },
    { "Estable",                        "Stable",                       "Est\xC3\xA1vel" },
    { "Beta",                           "Beta",                         "Beta" },
    { "Tienes",                         "You have",                     "Voc\xC3\xAA tem" },
    { "Nueva",                          "New",                          "Nova" },
    { "Descarga",                       "Download",                     "Download" },
    { "Requiere reiniciar",             "Restart required",             "Requer reiniciar" },
    { "Sin reinicio",                   "No restart",                   "Sem reiniciar" },
    { "Nuevo",                          "New",                          "Novo" },
    { "Mejorado",                       "Improved",                     "Melhorado" },
    { "Corregido",                      "Fixed",                        "Corrigido" },
    { "Problemas conocidos",            "Known issues",                 "Problemas conhecidos" },
    { "Actualizar",                     "Update",                       "Atualizar" },
    { "M\xC3\xA1s tarde",               "Later",                        "Mais tarde" },
    { "Historial",                      "History",                      "Hist\xC3\xB3rico" },
    { "Omitir versi\xC3\xB3n",          "Skip version",                 "Pular vers\xC3\xA3o" },
    { "Continuar",                      "Continue",                     "Continuar" },
    { "Volver",                         "Back",                         "Voltar" },
    { "Novedades",                      "What's new",                   "Novidades" },
    { "Versiones anteriores",           "Previous versions",            "Vers\xC3\xB5" "es anteriores" },
    { "Sin historial en este Release.", "No history in this release.",  "Sem hist\xC3\xB3rico neste release." },
    { "Esta versi\xC3\xB3n no trae notas.", "This version has no notes.", "Esta vers\xC3\xA3o n\xC3\xA3o tem notas." },
    { "Despl\xC3\xA1zate con el stick", "Scroll with the stick",        "Role com o anal\xC3\xB3gico" }
};
#define S(id) (k_str[(id)][(g_lang >= 0 && g_lang < 3) ? g_lang : 0])

/* --- Estado --------------------------------------------------------- */
static UPD_MANIFEST g_m;
static BOOL         g_open      = FALSE;
static WN_MODE      g_mode      = WN_MODE_AVAILABLE;
static BOOL         g_history   = FALSE;
static char         g_installed[16];
static int          g_lang      = 0;
static float        g_scroll    = 0.0f;   /* desplazamiento animado */
static float        g_scrollTo  = 0.0f;   /* objetivo */
static float        g_scrollMax = 0.0f;   /* calculado al dibujar */
static DWORD        g_openTick  = 0;
static DWORD        g_repeatTick = 0;

#define SKIP_FILE "Hdd1:\\blue360_skipver.txt"

/* --- Utilidades ------------------------------------------------------- */
static float clampf(float v, float lo, float hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }

/* Parte src en lineas de ancho maximo maxW (en el lugar de los espacios). Devuelve el numero de lineas. */
static int wn_wrap(UINT font, const char* src, float maxW, char* dst, size_t cap) {
    size_t n = 0, lineStart = 0, lastSpace = (size_t)-1;
    int lines = 1;
    if (cap == 0u) return 0;
    dst[0] = '\0';
    for (; *src != '\0' && n + 1u < cap; src++) {
        char c = *src;
        dst[n] = c;
        dst[n + 1u] = '\0';
        if (c == '\n') {
            lineStart = n + 1u;
            lastSpace = (size_t)-1;
            lines++;
        } else {
            if (c == ' ') lastSpace = n;
            if (lastSpace != (size_t)-1 && lastSpace >= lineStart && Ui_MeasureText(font, dst + lineStart) > maxW) {
                dst[lastSpace] = '\n';
                lineStart = lastSpace + 1u;
                lastSpace = (size_t)-1;
                lines++;
            }
        }
        n++;
    }
    dst[n] = '\0';
    return lines;
}

/* Dibuja texto de varias lineas (separadas por '\n'). Devuelve la altura usada. */
static float wn_text_block(UINT font, float x, float y, DWORD color, const char* text) {
    char  line[256];
    float lh = Ui_GetFontLineHeight(font);
    float h = 0.0f;
    const char* p = text;
    while (*p != '\0') {
        const char* e = strchr(p, '\n');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        if (n >= sizeof(line)) n = sizeof(line) - 1u;
        memcpy(line, p, n);
        line[n] = '\0';
        Ui_DrawText(font, x, y + h, color, line);
        h += lh;
        if (e == NULL) break;
        p = e + 1;
    }
    return h;
}

static VOID wn_pill(float x, float y, const char* label, DWORD fill, DWORD textCol) {
    float w = Ui_MeasureText(UI_FONT_CAPTION, label) + 24.0f;
    Ui_FillRect(x, y, w, 26.0f, fill);
    Ui_DrawText(UI_FONT_CAPTION, x + 12.0f, y + 5.0f, textCol, label);
}

static DWORD cat_color(int cat) {
    switch (cat) {
    case UPDM_CAT_NEW:      return WN_GREEN;
    case UPDM_CAT_IMPROVED: return WN_BLUE;
    case UPDM_CAT_FIXED:    return WN_AMBER;
    default:                return WN_GRAY;
    }
}
static UINT cat_icon(int cat) {
    switch (cat) {
    case UPDM_CAT_NEW:      return UI_ICON_BOLT;
    case UPDM_CAT_IMPROVED: return UI_ICON_SLIDERS;
    case UPDM_CAT_FIXED:    return UI_ICON_CHECK;
    default:                return UI_ICON_WARN;
    }
}
static int cat_label(int cat) {
    switch (cat) {
    case UPDM_CAT_NEW:      return WS_CAT_NEW;
    case UPDM_CAT_IMPROVED: return WS_CAT_IMP;
    case UPDM_CAT_FIXED:    return WS_CAT_FIX;
    default:                return WS_CAT_KNOWN;
    }
}

static VOID fmt_size(unsigned long bytes, char* out, size_t cap) {
    if (bytes >= 1024ul * 1024ul) {
        unsigned long tenths = (bytes * 10ul) / (1024ul * 1024ul);
        _snprintf_s(out, cap, _TRUNCATE, "%lu.%lu MB", tenths / 10ul, tenths % 10ul);
    } else {
        _snprintf_s(out, cap, _TRUNCATE, "%lu KB", (bytes + 1023ul) / 1024ul);
    }
}

/* --- API -------------------------------------------------------------- */
VOID Wn_Open(const UPD_MANIFEST* m, WN_MODE mode, const char* installedVersion) {
    if (m == NULL) return;
    memcpy(&g_m, m, sizeof(g_m));
    g_mode = mode;
    g_history = FALSE;
    g_scroll = g_scrollTo = g_scrollMax = 0.0f;
    _snprintf_s(g_installed, sizeof(g_installed), _TRUNCATE, "%s", installedVersion ? installedVersion : "");
    g_openTick = GetTickCount();
    g_open = TRUE;
}

VOID    Wn_Close(VOID)  { g_open = FALSE; }
BOOL    Wn_IsOpen(VOID) { return g_open; }
WN_MODE Wn_Mode(VOID)   { return g_mode; }

WN_ACTION Wn_Input(const XINPUT_GAMEPAD* cur, const XINPUT_GAMEPAD* prev, DWORD nowTick) {
    WORD  pressed = (WORD)(cur->wButtons & (~prev->wButtons));
    float dir = 0.0f;
    float step = 64.0f;

    if (!g_open) return WN_ACT_NONE;
    if (nowTick - g_openTick < 350u) return WN_ACT_NONE; /* que el A que abrio la pantalla no actualice */

    if (g_mode == WN_MODE_INSTALLED) {
        if (pressed & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) { g_open = FALSE; return WN_ACT_CLOSE; }
    } else {
        if (pressed & XINPUT_GAMEPAD_A) { g_open = FALSE; return WN_ACT_UPDATE; }
        if (pressed & XINPUT_GAMEPAD_B) {
            if (g_history) { g_history = FALSE; g_scroll = g_scrollTo = 0.0f; return WN_ACT_MOVE; }
            g_open = FALSE;
            return WN_ACT_LATER;
        }
        if (pressed & XINPUT_GAMEPAD_Y) { Wn_SkipVersion(g_m.version); g_open = FALSE; return WN_ACT_SKIP; }
    }
    if (pressed & XINPUT_GAMEPAD_X) {
        g_history = !g_history;
        g_scroll = g_scrollTo = 0.0f;
        return WN_ACT_MOVE;
    }

    /* Desplazamiento: cruceta con repeticion, stick izquierdo proporcional, gatillos por pagina */
    if (cur->wButtons & XINPUT_GAMEPAD_DPAD_DOWN) dir = 1.0f;
    if (cur->wButtons & XINPUT_GAMEPAD_DPAD_UP)   dir = -1.0f;
    if (dir != 0.0f) {
        if ((pressed & (XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_UP)) != 0) {
            g_repeatTick = nowTick + 300u;
            g_scrollTo += dir * step;
        } else if ((LONG)(nowTick - g_repeatTick) >= 0) {
            g_repeatTick = nowTick + 70u;
            g_scrollTo += dir * step;
        }
    }
    if (cur->sThumbLY > 8000 || cur->sThumbLY < -8000) {
        g_scrollTo -= (float)cur->sThumbLY / 32767.0f * 14.0f;
    }
    if (cur->bRightTrigger > 64 && prev->bRightTrigger <= 64) g_scrollTo += 360.0f;
    if (cur->bLeftTrigger > 64 && prev->bLeftTrigger <= 64)   g_scrollTo -= 360.0f;
    g_scrollTo = clampf(g_scrollTo, 0.0f, g_scrollMax);
    return WN_ACT_NONE;
}

/* --- Dibujo ------------------------------------------------------------ */
static float draw_header(const UPDM_LANG* L) {
    char  buf[128], size[24];
    float x = WN_SAFE_X, y = WN_SAFE_Y + 8.0f;
    float px;
    BOOL  beta = (strcmp(g_m.channel, "beta") == 0);

    Ui_DrawColorLogoRect(x, y, 96.0f, 80.0f, 0xFFFFFFFFu);
    x += 120.0f;
    Ui_DrawText(UI_FONT_CAPTION, x, y + 2.0f, WN_BLUE, S(g_mode == WN_MODE_INSTALLED ? WS_KICKER_INST : WS_KICKER));
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "Blue360 v%s", g_m.version);
    Ui_DrawText(UI_FONT_PIVOT, x - 2.0f, y + 18.0f, WN_TEXT, buf);

    /* pastillas: canal, fecha */
    px = x + Ui_MeasureText(UI_FONT_PIVOT, buf) + 20.0f;
    wn_pill(px, y + 30.0f, S(beta ? WS_BETA : WS_STABLE), beta ? WN_AMBER : WN_GREEN, 0xFF0B0F16u);
    px += Ui_MeasureText(UI_FONT_CAPTION, S(beta ? WS_BETA : WS_STABLE)) + 34.0f;
    if (g_m.date[0] != '\0') {
        wn_pill(px, y + 30.0f, g_m.date, WN_PANEL_HI, WN_SUB);
    }

    /* titulo de la version */
    if (L->title[0] != '\0') {
        Ui_DrawText(UI_FONT_BODY, x, y + 72.0f, WN_SUB, L->title);
    }

    /* columna derecha: Tienes -> Nueva, tamano, reinicio */
    if (g_mode == WN_MODE_AVAILABLE) {
        float rx = UI_VIRTUAL_W - WN_SAFE_X;
        _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%s v%s   ->   %s v%s", S(WS_YOU_HAVE), g_installed,
                    S(WS_NEW_VER), g_m.version);
        Ui_DrawTextRight(UI_FONT_TITLE, rx, y + 8.0f, WN_TEXT, buf);
        fmt_size(UpdM_TotalSize(&g_m), size, sizeof(size));
        _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%s %s  \xE2\x80\xA2  %s", S(WS_SIZE), size,
                    S(g_m.restart ? WS_RESTART : WS_NO_RESTART));
        Ui_DrawTextRight(UI_FONT_BODY, rx, y + 42.0f, WN_SUB, buf);
    }
    y += 112.0f;
    Ui_FillGradRectH(WN_SAFE_X, y, WN_W, 2.0f, WN_BLUE, 0x002D8CFFu);
    return y + 18.0f;
}

static float draw_highlights(const UPDM_LANG* L, float y) {
    static char wrapped[UPDM_TEXT * 2];
    int   i, n = L->hlCount;
    float gap = 18.0f, cw, ch = 132.0f;
    if (n <= 0) return y;
    cw = (WN_W - gap * (float)(n - 1)) / (float)n;
    for (i = 0; i < n; i++) {
        float cx = WN_SAFE_X + (float)i * (cw + gap);
        DWORD acc = (i == 0) ? WN_GREEN : WN_BLUE;
        Ui_FillGradRect(cx, y, cw, ch, WN_PANEL_HI, WN_PANEL);
        Ui_FillRect(cx, y, cw, 4.0f, acc);
        Ui_DrawIcon(UI_ICON_BOLT, cx + 16.0f, y + 18.0f, 24.0f, acc);
        Ui_DrawText(UI_FONT_TITLE, cx + 50.0f, y + 16.0f, WN_TEXT, L->hl[i].title);
        if (L->hl[i].body[0] != '\0') {
            wn_wrap(UI_FONT_BODY, L->hl[i].body, cw - 32.0f, wrapped, sizeof(wrapped));
            Ui_SetScissor(cx, y, cw, ch - 8.0f);
            wn_text_block(UI_FONT_BODY, cx + 16.0f, y + 54.0f, WN_SUB, wrapped);
            Ui_ClearScissor();
        }
    }
    return y + ch + 22.0f;
}

/* Lista por categorias dentro de [top, bottom); devuelve la altura total del contenido. */
static float draw_items(const UPDM_LANG* L, float top, float bottom) {
    static char wrapped[UPDM_TEXT * 2];
    float lhB = Ui_GetFontLineHeight(UI_FONT_BODY);
    float y = top - g_scroll;
    float colW = WN_W - 48.0f;
    int   cat, i;
    BOOL  any = FALSE;

    Ui_SetScissor(WN_SAFE_X, top, WN_W, bottom - top);
    for (cat = 0; cat < UPDM_CAT_COUNT; cat++) {
        BOOL header = FALSE;
        for (i = 0; i < L->itemCount; i++) {
            int lines;
            if (L->items[i].cat != cat) continue;
            if (!header) {
                DWORD col = cat_color(cat);
                if (any) y += 10.0f;
                Ui_DrawIcon(cat_icon(cat), WN_SAFE_X, y + 2.0f, 22.0f, col);
                Ui_DrawText(UI_FONT_TITLE, WN_SAFE_X + 32.0f, y, col, S(cat_label(cat)));
                y += Ui_GetFontLineHeight(UI_FONT_TITLE) + 8.0f;
                header = TRUE;
                any = TRUE;
            }
            lines = wn_wrap(UI_FONT_BODY, L->items[i].text, colW, wrapped, sizeof(wrapped));
            Ui_FillRect(WN_SAFE_X + 34.0f, y + lhB * 0.5f - 3.0f, 6.0f, 6.0f, cat_color(cat));
            wn_text_block(UI_FONT_BODY, WN_SAFE_X + 48.0f, y, WN_TEXT, wrapped);
            y += (float)lines * lhB + 8.0f;
        }
    }
    if (!any) {
        Ui_DrawText(UI_FONT_BODY, WN_SAFE_X, y, WN_SUB, S(WS_NOTES_EMPTY));
        y += lhB;
    }
    Ui_ClearScissor();
    return (y + g_scroll) - top;
}

static float draw_history(float top, float bottom) {
    static char wrapped[UPDM_TEXT * 2];
    float lhB = Ui_GetFontLineHeight(UI_FONT_BODY);
    float y = top - g_scroll;
    int   i;
    Ui_DrawText(UI_FONT_TITLE, WN_SAFE_X, top - 40.0f, WN_BLUE, S(WS_HIST_TITLE));
    Ui_SetScissor(WN_SAFE_X, top, WN_W, bottom - top);
    if (g_m.histCount == 0) {
        Ui_DrawText(UI_FONT_BODY, WN_SAFE_X, y, WN_SUB, S(WS_HIST_EMPTY));
        y += lhB;
    }
    for (i = 0; i < g_m.histCount; i++) {
        char  head[48];
        int   lines = wn_wrap(UI_FONT_BODY, g_m.hist[i].summary, WN_W - 220.0f, wrapped, sizeof(wrapped));
        float h = (float)lines * lhB + 28.0f;
        if (h < 70.0f) h = 70.0f; /* version + fecha */
        Ui_FillRect(WN_SAFE_X, y, WN_W, h, (i & 1) ? WN_PANEL : WN_PANEL_HI);
        _snprintf_s(head, sizeof(head), _TRUNCATE, "v%s", g_m.hist[i].version);
        Ui_DrawText(UI_FONT_TITLE, WN_SAFE_X + 18.0f, y + 12.0f, WN_TEXT, head);
        Ui_DrawText(UI_FONT_CAPTION, WN_SAFE_X + 18.0f, y + 44.0f, WN_SUB, g_m.hist[i].date);
        wn_text_block(UI_FONT_BODY, WN_SAFE_X + 200.0f, y + 14.0f, WN_TEXT, wrapped);
        y += h + 6.0f;
    }
    Ui_ClearScissor();
    return (y + g_scroll) - top;
}

static VOID draw_footer(float y) {
    float x = WN_SAFE_X;
    Ui_FillRect(WN_SAFE_X, y - 14.0f, WN_W, 1.0f, WN_RULE);
    if (g_mode == WN_MODE_INSTALLED) {
        Ui_DrawXboxBtn(x, y, 26.0f, "A", 0xFF5DC21Eu);
        Ui_DrawText(UI_FONT_BODY, x + 34.0f, y, WN_TEXT, S(WS_CONTINUE));
        x += 64.0f + Ui_MeasureText(UI_FONT_BODY, S(WS_CONTINUE));
    } else {
        Ui_DrawXboxBtn(x, y, 26.0f, "A", 0xFF5DC21Eu);
        Ui_DrawText(UI_FONT_BODY, x + 34.0f, y, WN_TEXT, S(WS_UPDATE));
        x += 64.0f + Ui_MeasureText(UI_FONT_BODY, S(WS_UPDATE));
        Ui_DrawXboxBtn(x, y, 26.0f, "B", WN_RED);
        Ui_DrawText(UI_FONT_BODY, x + 34.0f, y, WN_TEXT, S(g_history ? WS_BACK : WS_LATER));
        x += 64.0f + Ui_MeasureText(UI_FONT_BODY, S(g_history ? WS_BACK : WS_LATER));
        Ui_DrawXboxBtn(x, y, 26.0f, "Y", WN_AMBER);
        Ui_DrawText(UI_FONT_BODY, x + 34.0f, y, WN_TEXT, S(WS_SKIP));
        x += 64.0f + Ui_MeasureText(UI_FONT_BODY, S(WS_SKIP));
    }
    Ui_DrawXboxBtn(x, y, 26.0f, "X", WN_BLUE);
    Ui_DrawText(UI_FONT_BODY, x + 34.0f, y, WN_TEXT, S(g_history ? WS_NOTES : WS_HISTORY));
    if (g_scrollMax > 0.0f) {
        Ui_DrawTextRight(UI_FONT_CAPTION, UI_VIRTUAL_W - WN_SAFE_X, y + 4.0f, WN_SUB, S(WS_SCROLL));
    }
}

static VOID draw_scrollbar(float top, float bottom, float content) {
    float track = bottom - top, thumb, pos;
    if (content <= track) return;
    thumb = clampf(track * track / content, 40.0f, track);
    pos = (g_scrollMax > 0.0f) ? (g_scroll / g_scrollMax) * (track - thumb) : 0.0f;
    Ui_FillRect(UI_VIRTUAL_W - WN_SAFE_X + 18.0f, top, 4.0f, track, WN_RULE);
    Ui_FillRect(UI_VIRTUAL_W - WN_SAFE_X + 18.0f, top + pos, 4.0f, thumb, WN_BLUE);
}

VOID Wn_Draw(int lang, DWORD nowTick) {
    const UPDM_LANG* L;
    float top, bottom = UI_VIRTUAL_H - WN_SAFE_Y - 56.0f, content;
    float t = clampf((float)(nowTick - g_openTick) / 220.0f, 0.0f, 1.0f);
    if (!g_open) return;
    g_lang = lang;
    L = UpdM_Lang(&g_m, lang);

    /* fondo opaco con entrada suave */
    Ui_FillGradRect(0.0f, 0.0f, UI_VIRTUAL_W, UI_VIRTUAL_H, WN_BG_TOP, WN_BG_BOT);
    Ui_FillGradRectH(0.0f, 0.0f, UI_VIRTUAL_W * (0.35f + 0.65f * t), 3.0f, WN_GREEN, WN_BLUE);

    top = draw_header(L);
    g_scroll += (g_scrollTo - g_scroll) * 0.28f;
    if (g_history) {
        top += 44.0f;
        content = draw_history(top, bottom);
    } else {
        top = draw_highlights(L, top); /* las tarjetas quedan fijas; la lista se desplaza debajo */
        content = draw_items(L, top, bottom);
    }
    g_scrollMax = (content > bottom - top) ? content - (bottom - top) : 0.0f;
    g_scrollTo = clampf(g_scrollTo, 0.0f, g_scrollMax);
    draw_scrollbar(top, bottom, content);
    draw_footer(UI_VIRTUAL_H - WN_SAFE_Y - 30.0f);
}

/* --- Omitir version ------------------------------------------------------ */
BOOL Wn_IsVersionSkipped(const char* version) {
    char   buf[24];
    DWORD  got = 0;
    BOOL   ok;
    HANDLE h = CreateFileA(SKIP_FILE, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE || version == NULL) {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        return FALSE;
    }
    ok = ReadFile(h, buf, sizeof(buf) - 1u, &got, NULL);
    CloseHandle(h);
    if (!ok) return FALSE;
    buf[got] = '\0';
    buf[strcspn(buf, "\r\n")] = '\0';
    return strcmp(buf, version) == 0;
}

VOID Wn_SkipVersion(const char* version) {
    DWORD  done = 0;
    HANDLE h;
    if (version == NULL || version[0] == '\0') return;
    h = CreateFileA(SKIP_FILE, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    WriteFile(h, version, (DWORD)strlen(version), &done, NULL);
    CloseHandle(h);
}
