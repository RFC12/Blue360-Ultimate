/* Pruebas del manifiesto de actualizacion v2 (manager/update_manifest.c) en el PC.
 *   gcc -std=c89 -Wall -Wextra -Imanager tools/hosttest/test_update_manifest.c manager/update_manifest.c
 *   ./a.out                 pruebas fijas + 200000 entradas aleatorias/mutadas
 *   ./a.out archivo.txt     ademas analiza ese manifiesto e imprime lo que entiende (lo usa tools/release.py)
 * Con clang -fsanitize=address,undefined se detectan lecturas o escrituras fuera de limites. */
#include "update_manifest.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { printf("FALLO %s:%d: %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

static const char* k_sha = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

static int parse_str(const char* s, UPD_MANIFEST* m) { return UpdM_Parse(s, (unsigned long)strlen(s), m); }

static void test_valid(void) {
    static UPD_MANIFEST m;
    char buf[2048];
    const UPDM_LANG* L;
    sprintf(buf,
            "\xEF\xBB\xBF# comentario\r\n"
            "format=2\r\nversion=3.5.0\nchannel=beta\ndate=2026-12-13\nrestart=1\nmin_from=3.4.0\n"
            "file=plugin 1000 %s\nfile=manager 2000 %s\n"
            "title.es=Blue360 Ultimate\nhl.es=Actualizaciones|Ahora ves las novedades\nhl.es=Sin descripcion\n"
            "new.es=Pantalla de novedades\nfix.es=Arreglo\nimp.es=Mejora\nknown.es=Problema\n"
            "new.en=What's new screen\nbadge=updates\nhist=3.4.0|2026-12-01|Version anterior\n"
            "desconocida=se ignora\nfoo.xx=idioma desconocido\n", k_sha, k_sha);
    CHECK(parse_str(buf, &m) == 1);
    CHECK(strcmp(m.version, "3.5.0") == 0);
    CHECK(strcmp(m.channel, "beta") == 0);
    CHECK(m.restart == 1);
    CHECK(m.fileCount == 2);
    CHECK(UpdM_FindFile(&m, "manager") != NULL && UpdM_FindFile(&m, "manager")->size == 2000ul);
    CHECK(UpdM_FindFile(&m, "plugin")->sha[0] == 0x01 && UpdM_FindFile(&m, "plugin")->sha[31] == 0xEF);
    CHECK(UpdM_TotalSize(&m) == 3000ul);
    L = UpdM_Lang(&m, 0);
    CHECK(L->hlCount == 2 && strcmp(L->hl[0].title, "Actualizaciones") == 0 && L->hl[1].body[0] == '\0');
    CHECK(L->itemCount == 4 && L->items[1].cat == UPDM_CAT_FIXED);
    CHECK(UpdM_Lang(&m, 1)->itemCount == 1);
    CHECK(UpdM_Lang(&m, 2) == &m.lang[0]); /* pt vacio -> es */
    CHECK(m.histCount == 1 && strcmp(m.hist[0].version, "3.4.0") == 0);
    CHECK(UpdM_HasBadge(&m, "updates") && !UpdM_HasBadge(&m, "music"));
    CHECK(UpdM_CanUpdateFrom(&m, "3.4.0") == 1);
    CHECK(UpdM_CanUpdateFrom(&m, "3.3.1") == 0); /* por debajo de min_from */
    CHECK(UpdM_CanUpdateFrom(&m, "3.5.0") == 0); /* misma version */
    CHECK(UpdM_CanUpdateFrom(&m, "4.0.0") == 0); /* nunca downgrade */
}

static void test_invalid(void) {
    static UPD_MANIFEST m;
    char buf[1024];
    CHECK(parse_str("", &m) == 0);
    CHECK(UpdM_Parse(NULL, 10ul, &m) == 0);
    sprintf(buf, "version=3.5.0\nfile=plugin 10 %s\n", k_sha);               CHECK(parse_str(buf, &m) == 0); /* sin format */
    sprintf(buf, "format=3\nversion=3.5.0\nfile=plugin 10 %s\n", k_sha);     CHECK(parse_str(buf, &m) == 0);
    sprintf(buf, "format=2\nversion=3.5\xff\nfile=plugin 10 %s\n", k_sha);   CHECK(parse_str(buf, &m) == 0);
    sprintf(buf, "format=2\nversion=1.2.3.4\nfile=plugin 10 %s\n", k_sha);   CHECK(parse_str(buf, &m) == 0);
    CHECK(parse_str("format=2\nversion=3.5.0\n", &m) == 0);                   /* sin archivos */
    sprintf(buf, "format=2\nversion=3.5.0\nfile=plugin 0 %s\n", k_sha);      CHECK(parse_str(buf, &m) == 0);
    sprintf(buf, "format=2\nversion=3.5.0\nfile=plugin 99999999999 %s\n", k_sha); CHECK(parse_str(buf, &m) == 0);
    CHECK(parse_str("format=2\nversion=3.5.0\nfile=plugin 10 abcd\n", &m) == 0);
    sprintf(buf, "format=2\nversion=3.5.0\nfile=Plug!n 10 %s\n", k_sha);     CHECK(parse_str(buf, &m) == 0);
    sprintf(buf, "format=2\nversion=3.5.0\nfile=plugin 10 %sff\n", k_sha);   CHECK(parse_str(buf, &m) == 0);
    /* duplicados: solo cuenta el primero */
    sprintf(buf, "format=2\nversion=3.5.0\nfile=plugin 10 %s\nfile=plugin 20 %s\n", k_sha, k_sha);
    CHECK(parse_str(buf, &m) == 1 && m.fileCount == 1 && m.files[0].size == 10ul);
}

static void test_limits(void) {
    static UPD_MANIFEST m;
    static char buf[200000];
    size_t n;
    int i;
    n = (size_t)sprintf(buf, "format=2\nversion=9.9.9\nfile=plugin 10 %s\n", k_sha);
    for (i = 0; i < 100; i++) n += (size_t)sprintf(buf + n, "new.es=Elemento %d\nhl.es=T%d|B\nbadge=b%d\nhist=1.0.%d|d|s\n", i, i, i, i);
    /* linea de 3000 bytes de texto UTF-8 de 2 bytes por caracter */
    n += (size_t)sprintf(buf + n, "title.es=");
    for (i = 0; i < 1500; i++) { buf[n++] = (char)0xC3; buf[n++] = (char)0xB1; }
    buf[n++] = '\n';
    CHECK(UpdM_Parse(buf, (unsigned long)n, &m) == 1);
    CHECK(m.lang[0].itemCount == UPDM_MAX_ITEMS);
    CHECK(m.lang[0].hlCount == UPDM_MAX_HL);
    CHECK(m.badgeCount == UPDM_MAX_BADGES);
    CHECK(m.histCount == UPDM_MAX_HIST);
    /* el titulo se recorta sin partir un caracter de 2 bytes */
    n = strlen(m.lang[0].title);
    CHECK(n < UPDM_TEXT && (n % 2u) == 0u);
}

static void test_versions(void) {
    CHECK(UpdM_CompareVersions("3.10.0", "3.9.9") > 0);
    CHECK(UpdM_CompareVersions("3.4", "3.4.0") == 0);
    CHECK(UpdM_CompareVersions("3.4.0", "3.4.1") < 0);
    CHECK(UpdM_CompareVersions("", "0.0.0") == 0);
    CHECK(UpdM_CompareVersions(NULL, "1") < 0);
}

static unsigned long g_rng = 12345ul;
static unsigned long rnd(void) { g_rng = g_rng * 1103515245ul + 12345ul; return (g_rng >> 8) & 0xFFFFFFul; }

static void fuzz(int rounds) {
    static UPD_MANIFEST m;
    static char seed[4096], buf[8192];
    static const char* frags[] = { "format=2\n", "version=", "1.2.3", "file=plugin ", "file=manager ", " 123 ",
        "hl.es=", "|", "\n", "\r\n", "new.en=", "hist=", "badge=", "title.pt=", "=", ".", "\xC3", "\xB1", "\0" };
    int r, n0;
    n0 = sprintf(seed, "format=2\nversion=3.5.0\nfile=plugin 10 %s\nhl.es=a|b\nnew.es=x\nhist=1.0.0|d|s\n", k_sha);
    for (r = 0; r < rounds; r++) {
        int n = 0, k, ops = (int)(rnd() % 40ul);
        if (r & 1) { memcpy(buf, seed, (size_t)n0); n = n0; }
        for (k = 0; k < ops && n < (int)sizeof(buf) - 80; k++) {
            unsigned long op = rnd() % 4ul;
            if (op == 0ul) {               /* fragmento conocido */
                const char* f = frags[rnd() % (sizeof(frags) / sizeof(frags[0]))];
                size_t fl = (f[0] == '\0') ? 1u : strlen(f);
                memcpy(buf + n, f, fl); n += (int)fl;
            } else if (op == 1ul) {        /* bytes al azar */
                int c = (int)(rnd() % 64ul);
                while (c-- > 0) buf[n++] = (char)(rnd() & 0xFFul);
            } else if (op == 2ul && n > 0) { /* mutar un byte */
                buf[rnd() % (unsigned long)n] = (char)(rnd() & 0xFFul);
            } else if (n > 0) {             /* cortar */
                n = (int)(rnd() % (unsigned long)n);
            }
        }
        if (UpdM_Parse(buf, (unsigned long)n, &m)) {
            int i;
            CHECK(m.fileCount >= 1 && m.fileCount <= UPDM_MAX_FILES);
            for (i = 0; i < UPDM_LANGS; i++) CHECK(m.lang[i].itemCount <= UPDM_MAX_ITEMS);
            CHECK(strlen(m.version) < sizeof(m.version));
            (void)UpdM_Lang(&m, (int)(rnd() % 5ul) - 1);
        }
    }
}

static int dump_file(const char* path) {
    static UPD_MANIFEST m;
    static char buf[65536];
    FILE* fp = fopen(path, "rb");
    size_t n;
    int i, l;
    if (fp == NULL) { printf("No se puede abrir %s\n", path); return 1; }
    n = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    if (!UpdM_Parse(buf, (unsigned long)n, &m)) { printf("MANIFIESTO INVALIDO: %s\n", path); return 1; }
    printf("OK v%s canal=%s fecha=%s reinicio=%d min_from=%s archivos=%d tamano=%lu\n", m.version, m.channel,
           m.date, m.restart, m.minFrom[0] ? m.minFrom : "-", m.fileCount, UpdM_TotalSize(&m));
    for (l = 0; l < UPDM_LANGS; l++) {
        const UPDM_LANG* L = &m.lang[l];
        printf("  [%d] titulo='%s' destacados=%d entradas=%d\n", l, L->title, L->hlCount, L->itemCount);
        for (i = 0; i < L->itemCount; i++) printf("      %d %s\n", L->items[i].cat, L->items[i].text);
    }
    return 0;
}

int main(int argc, char** argv) {
    test_valid();
    test_invalid();
    test_limits();
    test_versions();
    fuzz(200000);
    if (argc > 1 && dump_file(argv[1]) != 0) g_fail++;
    if (g_fail) printf("update_manifest: %d FALLOS\n", g_fail);
    else        printf("update_manifest: todas las pruebas OK\n");
    return g_fail ? 1 : 0;
}
