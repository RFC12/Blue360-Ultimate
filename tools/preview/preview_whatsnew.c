/*
 * Vista previa en el PC de la pantalla "Novedades" (manager/ui_whatsnew.c) sin consola ni XDK.
 * Implementa la API de manager/ui_d3d9.h con cairo + las fuentes Selawik de tools/fonts y guarda PNG.
 * Los iconos y el logo son marcadores simples (en la consola salen del atlas real).
 *
 *   sh tools/preview/build.sh            (deja los PNG en build/preview)
 */
#include <cairo.h>
#include <cairo-ft.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xtl.h"
#include "ui_d3d9.h"
#include "ui_whatsnew.h"

static cairo_t*          cr;
static cairo_surface_t*  surf;
static cairo_font_face_t* faces[4];
static const double      sizes[4] = { 40.0, 22.0, 18.0, 14.0 };
static DWORD             g_tick = 100000;
static char              g_fontDir[512];

/* ---- stubs de Win32 que usa ui_whatsnew.c ---- */
DWORD GetTickCount(void) { return g_tick; }
HANDLE CreateFileA(LPCSTR a, DWORD b, DWORD c, void* d, DWORD e, DWORD f, HANDLE g) {
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; return INVALID_HANDLE_VALUE;
}
BOOL ReadFile(HANDLE a, void* b, DWORD c, DWORD* d, void* e) { (void)a; (void)b; (void)c; (void)d; (void)e; return FALSE; }
BOOL WriteFile(HANDLE a, const void* b, DWORD c, DWORD* d, void* e) { (void)a; (void)b; (void)c; (void)d; (void)e; return FALSE; }
BOOL CloseHandle(HANDLE a) { (void)a; return TRUE; }
int _snprintf_s(char* buf, size_t cap, size_t trunc, const char* fmt, ...) {
    va_list ap; int n; (void)trunc;
    va_start(ap, fmt); n = vsnprintf(buf, cap, fmt, ap); va_end(ap); return n;
}

static void argb(DWORD c) {
    cairo_set_source_rgba(cr, ((c >> 16) & 255) / 255.0, ((c >> 8) & 255) / 255.0, (c & 255) / 255.0, ((c >> 24) & 255) / 255.0);
}
static void font(UINT id) { cairo_set_font_face(cr, faces[id & 3u]); cairo_set_font_size(cr, sizes[id & 3u]); }

VOID Ui_FillRect(float x, float y, float w, float h, DWORD c) { argb(c); cairo_rectangle(cr, x, y, w, h); cairo_fill(cr); }
static void grad(float x, float y, float w, float h, DWORD a, DWORD b, int horiz) {
    cairo_pattern_t* p = horiz ? cairo_pattern_create_linear(x, 0, x + w, 0) : cairo_pattern_create_linear(0, y, 0, y + h);
    cairo_pattern_add_color_stop_rgba(p, 0, ((a >> 16) & 255) / 255.0, ((a >> 8) & 255) / 255.0, (a & 255) / 255.0, ((a >> 24) & 255) / 255.0);
    cairo_pattern_add_color_stop_rgba(p, 1, ((b >> 16) & 255) / 255.0, ((b >> 8) & 255) / 255.0, (b & 255) / 255.0, ((b >> 24) & 255) / 255.0);
    cairo_set_source(cr, p); cairo_rectangle(cr, x, y, w, h); cairo_fill(cr); cairo_pattern_destroy(p);
}
VOID Ui_FillGradRect(float x, float y, float w, float h, DWORD a, DWORD b)  { grad(x, y, w, h, a, b, 0); }
VOID Ui_FillGradRectH(float x, float y, float w, float h, DWORD a, DWORD b) { grad(x, y, w, h, a, b, 1); }
VOID Ui_SetScissor(float x, float y, float w, float h) { cairo_save(cr); cairo_rectangle(cr, x, y, w, h); cairo_clip(cr); }
VOID Ui_ClearScissor(VOID) { cairo_restore(cr); }
VOID Ui_DrawIcon(UINT id, float x, float y, float s, DWORD c) {
    (void)id; argb(c); cairo_new_path(cr); cairo_arc(cr, x + s / 2, y + s / 2, s * 0.38, 0, 6.2832); cairo_set_line_width(cr, 3); cairo_stroke(cr);
}
VOID Ui_DrawColorLogoRect(float x, float y, float w, float h, DWORD t) {
    (void)t; grad(x, y, w, h, 0xFF2D8CFFu, 0xFF1450A8u, 0);
    cairo_set_source_rgb(cr, 1, 1, 1); font(1); cairo_move_to(cr, x + 10, y + h / 2 + 8); cairo_show_text(cr, "B360");
}
VOID Ui_DrawXboxBtn(float x, float y, float s, const char* label, DWORD c) {
    argb(c); cairo_new_path(cr); cairo_arc(cr, x + s / 2, y + s / 2 + 2, s / 2, 0, 6.2832); cairo_fill(cr);
    cairo_set_source_rgb(cr, 1, 1, 1); font(3); cairo_move_to(cr, x + s / 2 - 4.5, y + s / 2 + 7); cairo_show_text(cr, label);
}
/* wn_wrap mide cadenas a medio construir: se quita una secuencia UTF-8 incompleta al final (la consola la ignora) */
static const char* utf8_ok(const char* t) {
    static char b[1024]; size_t n = strlen(t), i;
    if (n >= sizeof(b)) n = sizeof(b) - 1;
    memcpy(b, t, n); b[n] = 0;
    i = n; while (i > 0 && (((unsigned char)b[i - 1]) & 0xC0) == 0x80) i--;
    if (i > 0 && ((unsigned char)b[i - 1]) >= 0xC0) {
        unsigned char c = (unsigned char)b[i - 1]; size_t need = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
        if (n - (i - 1) < need) b[i - 1] = 0;
    }
    return b;
}
float Ui_MeasureText(UINT id, const char* t) { cairo_text_extents_t e; font(id); cairo_text_extents(cr, utf8_ok(t), &e); return (float)e.x_advance; }
float Ui_GetFontLineHeight(UINT id) { static const float lh[4] = { 48, 28, 24, 18 }; return lh[id & 3u]; }
VOID Ui_DrawText(UINT id, float x, float y, DWORD c, const char* t) {
    argb(c); font(id); cairo_move_to(cr, x, y + sizes[id & 3u] * 0.95); cairo_show_text(cr, t);
}
VOID Ui_DrawTextRight(UINT id, float rx, float y, DWORD c, const char* t) { Ui_DrawText(id, rx - Ui_MeasureText(id, t), y, c, t); }

static cairo_font_face_t* load(FT_Library lib, const char* file) {
    char path[600]; FT_Face f;
    snprintf(path, sizeof(path), "%s/%s", g_fontDir, file);
    if (FT_New_Face(lib, path, 0, &f)) { fprintf(stderr, "no se pudo abrir %s\n", path); exit(1); }
    return cairo_ft_font_face_create_for_ft_face(f, 0);
}

static int read_file(const char* path, char* buf, size_t cap) {
    FILE* fp = fopen(path, "rb"); size_t n;
    if (!fp) { fprintf(stderr, "no se pudo abrir %s\n", path); exit(1); }
    n = fread(buf, 1, cap - 1, fp); fclose(fp); buf[n] = 0; return (int)n;
}

static void shot(const char* out, int lang, int scrollSteps, int history) {
    XINPUT_GAMEPAD cur, prev; int i;
    memset(&cur, 0, sizeof(cur)); memset(&prev, 0, sizeof(prev));
    Wn_Draw(lang, g_tick); /* primer cuadro: calcula el maximo de desplazamiento */
    g_tick += 1000;
    if (history) { cur.wButtons = XINPUT_GAMEPAD_X; Wn_Input(&cur, &prev, g_tick); cur.wButtons = 0; }
    for (i = 0; i < scrollSteps; i++) {
        cur.bRightTrigger = 255; Wn_Input(&cur, &prev, g_tick); prev = cur; cur.bRightTrigger = 0; Wn_Input(&cur, &prev, g_tick); prev = cur;
    }
    for (i = 0; i < 40; i++) { g_tick += 16; Wn_Draw(lang, g_tick); } /* deja asentar la animacion */
    if (cairo_status(cr)) fprintf(stderr, "cairo: %s\n", cairo_status_to_string(cairo_status(cr)));
    cairo_surface_write_to_png(surf, out);
    printf("%s\n", out);
}

int main(int argc, char** argv) {
    static char text[65536]; static UPD_MANIFEST m;
    FT_Library lib; char out[600]; const char* dir;
    int n;
    if (argc < 4) { fprintf(stderr, "uso: %s manifiesto.txt carpeta_fuentes carpeta_salida\n", argv[0]); return 2; }
    n = read_file(argv[1], text, sizeof(text));
    if (!UpdM_Parse(text, (unsigned long)n, &m)) { fprintf(stderr, "manifiesto invalido\n"); return 1; }
    snprintf(g_fontDir, sizeof(g_fontDir), "%s", argv[2]); dir = argv[3];
    FT_Init_FreeType(&lib);
    faces[0] = load(lib, "selawksl.ttf"); faces[1] = load(lib, "selawksb.ttf");
    faces[2] = load(lib, "selawk.ttf");   faces[3] = load(lib, "selawksb.ttf");
    surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1280, 720); cr = cairo_create(surf);
    cairo_set_source_rgb(cr, 0, 0, 0); cairo_paint(cr);

    Wn_Open(&m, WN_MODE_AVAILABLE, "3.4.0");
    snprintf(out, sizeof(out), "%s/novedades_es.png", dir);        shot(out, 0, 0, 0);
    snprintf(out, sizeof(out), "%s/novedades_es_scroll.png", dir); shot(out, 0, 1, 0);
    Wn_Open(&m, WN_MODE_AVAILABLE, "3.4.0");
    snprintf(out, sizeof(out), "%s/novedades_historial.png", dir); shot(out, 0, 0, 1);
    Wn_Open(&m, WN_MODE_AVAILABLE, "3.4.0");
    snprintf(out, sizeof(out), "%s/novedades_en.png", dir);        shot(out, 1, 0, 0);
    Wn_Open(&m, WN_MODE_INSTALLED, "3.5.0");
    snprintf(out, sizeof(out), "%s/lo_nuevo_instalado.png", dir);  shot(out, 0, 0, 0);
    return 0;
}
