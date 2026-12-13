/* Analizador del manifiesto de actualizacion v2. C89 portable; ver update_manifest.h. */
#include "update_manifest.h"
#include <string.h>

#define UPDM_LINE_MAX 512

static const char* const k_langs[UPDM_LANGS] = { "es", "en", "pt" };
static const char* const k_cats[UPDM_CAT_COUNT] = { "new", "imp", "fix", "known" };

/* Copia como mucho cap-1 bytes y termina en cero. Recorta en un limite de caracter UTF-8. */
static void copy_text(char* dst, unsigned long cap, const char* src, unsigned long n) {
    if (cap == 0ul) return;
    if (n > cap - 1ul) {
        n = cap - 1ul;
        while (n > 0ul && (((unsigned char)src[n]) & 0xC0u) == 0x80u) n--; /* no partir un caracter */
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static int is_digit(char c) { return c >= '0' && c <= '9'; }

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* "x.y.z" con 1..3 componentes numericos de hasta 5 cifras; nada mas. */
static int valid_version(const char* v) {
    int parts = 0, digits = 0;
    if (*v == '\0') return 0;
    for (;; v++) {
        if (is_digit(*v)) {
            if (++digits > 5) return 0;
        } else if (*v == '.' || *v == '\0') {
            if (digits == 0) return 0;
            parts++;
            digits = 0;
            if (*v == '\0') break;
            if (parts >= 3) return 0;
        } else {
            return 0;
        }
    }
    return parts >= 1 && parts <= 3;
}

static void parse_ver(const char* v, long out[3]) {
    int i = 0;
    out[0] = out[1] = out[2] = 0;
    while (*v != '\0' && i < 3) {
        long n = 0;
        int  d = 0;
        while (is_digit(*v) && d < 6) { n = n * 10 + (*v - '0'); v++; d++; }
        out[i++] = n;
        while (*v != '\0' && *v != '.') v++;
        if (*v == '.') v++;
    }
}

int UpdM_CompareVersions(const char* a, const char* b) {
    long x[3], y[3];
    int  i;
    parse_ver(a ? a : "", x);
    parse_ver(b ? b : "", y);
    for (i = 0; i < 3; i++) {
        if (x[i] != y[i]) return (x[i] > y[i]) ? 1 : -1;
    }
    return 0;
}

static int lang_index(const char* code, unsigned long n) {
    int i;
    for (i = 0; i < UPDM_LANGS; i++) {
        if (n == 2ul && code[0] == k_langs[i][0] && code[1] == k_langs[i][1]) return i;
    }
    return -1;
}

/* "plugin 12345 <64 hex>" */
static int parse_file(const char* v, UPDM_FILE* f) {
    const char* sp = strchr(v, ' ');
    unsigned long n, size = 0ul;
    int i, digits = 0;
    if (sp == NULL) return 0;
    n = (unsigned long)(sp - v);
    if (n == 0ul || n >= sizeof(f->name)) return 0;
    for (i = 0; i < (int)n; i++) {
        char c = v[i];
        if (!((c >= 'a' && c <= 'z') || is_digit(c) || c == '_')) return 0;
    }
    copy_text(f->name, sizeof(f->name), v, n);
    v = sp + 1;
    while (is_digit(*v)) {
        if (++digits > 9) return 0;
        size = size * 10ul + (unsigned long)(*v - '0');
        v++;
    }
    if (digits == 0 || *v != ' ' || size == 0ul || size > UPDM_MAX_FILE_SIZE) return 0;
    v++;
    for (i = 0; i < 32; i++) {
        int hi = hexval(v[i * 2]), lo;
        if (hi < 0) return 0;
        lo = hexval(v[i * 2 + 1]);
        if (lo < 0) return 0;
        f->sha[i] = (unsigned char)((hi << 4) | lo);
    }
    if (v[64] != '\0') return 0;
    f->size = size;
    return 1;
}

static void handle_line(UPD_MANIFEST* m, char* line, int* haveVersion, int* haveFormat) {
    char*         eq = strchr(line, '=');
    char*         key;
    char*         val;
    char*         dot;
    unsigned long klen;
    int           li = -1, c;

    if (eq == NULL || eq == line) return;
    *eq = '\0';
    key = line;
    val = eq + 1;
    klen = (unsigned long)strlen(key);

    if (strcmp(key, "format") == 0) {
        m->format = (val[0] == '2' && val[1] == '\0') ? 2 : -1;
        *haveFormat = 1;
        return;
    }
    if (strcmp(key, "version") == 0) {
        if (valid_version(val) && strlen(val) < sizeof(m->version)) {
            copy_text(m->version, sizeof(m->version), val, (unsigned long)strlen(val));
            *haveVersion = 1;
        }
        return;
    }
    if (strcmp(key, "channel") == 0) {
        if (strcmp(val, "stable") == 0 || strcmp(val, "beta") == 0)
            copy_text(m->channel, sizeof(m->channel), val, (unsigned long)strlen(val));
        return;
    }
    if (strcmp(key, "date") == 0)    { copy_text(m->date, sizeof(m->date), val, (unsigned long)strlen(val)); return; }
    if (strcmp(key, "restart") == 0) { m->restart = (val[0] == '1'); return; }
    if (strcmp(key, "min_from") == 0) {
        if (valid_version(val)) copy_text(m->minFrom, sizeof(m->minFrom), val, (unsigned long)strlen(val));
        return;
    }
    if (strcmp(key, "file") == 0) {
        UPDM_FILE f;
        int i;
        if (m->fileCount >= UPDM_MAX_FILES || !parse_file(val, &f)) return;
        for (i = 0; i < m->fileCount; i++) if (strcmp(m->files[i].name, f.name) == 0) return; /* sin duplicados */
        m->files[m->fileCount++] = f;
        return;
    }
    if (strcmp(key, "badge") == 0) {
        if (m->badgeCount < UPDM_MAX_BADGES && val[0] != '\0') {
            copy_text(m->badges[m->badgeCount], UPDM_SHORT, val, (unsigned long)strlen(val));
            m->badgeCount++;
        }
        return;
    }
    if (strcmp(key, "hist") == 0) {
        char* p1 = strchr(val, '|');
        char* p2 = p1 ? strchr(p1 + 1, '|') : NULL;
        UPDM_HIST* h;
        if (p2 == NULL || m->histCount >= UPDM_MAX_HIST) return;
        *p1 = '\0'; *p2 = '\0';
        if (!valid_version(val) || strlen(val) >= sizeof(h->version)) return;
        h = &m->hist[m->histCount++];
        copy_text(h->version, sizeof(h->version), val, (unsigned long)strlen(val));
        copy_text(h->date, sizeof(h->date), p1 + 1, (unsigned long)strlen(p1 + 1));
        copy_text(h->summary, sizeof(h->summary), p2 + 1, (unsigned long)strlen(p2 + 1));
        return;
    }

    /* Claves con idioma: <base>.<lang> */
    dot = strchr(key, '.');
    if (dot == NULL) return;
    li = lang_index(dot + 1, klen - (unsigned long)(dot + 1 - key));
    if (li < 0 || val[0] == '\0') return;
    *dot = '\0';
    {
        UPDM_LANG* L = &m->lang[li];
        if (strcmp(key, "title") == 0) {
            copy_text(L->title, sizeof(L->title), val, (unsigned long)strlen(val));
            return;
        }
        if (strcmp(key, "hl") == 0) {
            char* bar = strchr(val, '|');
            UPDM_HL* h;
            if (L->hlCount >= UPDM_MAX_HL) return;
            h = &L->hl[L->hlCount++];
            if (bar != NULL) {
                copy_text(h->title, sizeof(h->title), val, (unsigned long)(bar - val));
                copy_text(h->body, sizeof(h->body), bar + 1, (unsigned long)strlen(bar + 1));
            } else {
                copy_text(h->title, sizeof(h->title), val, (unsigned long)strlen(val));
                h->body[0] = '\0';
            }
            return;
        }
        for (c = 0; c < UPDM_CAT_COUNT; c++) {
            if (strcmp(key, k_cats[c]) == 0) {
                UPDM_ITEM* it;
                if (L->itemCount >= UPDM_MAX_ITEMS) return;
                it = &L->items[L->itemCount++];
                it->cat = (unsigned char)c;
                copy_text(it->text, sizeof(it->text), val, (unsigned long)strlen(val));
                return;
            }
        }
    }
}

int UpdM_Parse(const char* text, unsigned long len, UPD_MANIFEST* out) {
    char          line[UPDM_LINE_MAX];
    unsigned long i = 0ul;
    int           haveVersion = 0, haveFormat = 0;

    if (out == NULL) return 0;
    memset(out, 0, sizeof(*out));
    copy_text(out->channel, sizeof(out->channel), "stable", 6ul);
    if (text == NULL) return 0;

    /* BOM UTF-8 opcional */
    if (len >= 3ul && (unsigned char)text[0] == 0xEFu && (unsigned char)text[1] == 0xBBu &&
        (unsigned char)text[2] == 0xBFu) {
        i = 3ul;
    }
    while (i < len) {
        unsigned long start = i, n;
        while (i < len && text[i] != '\n') i++;
        n = i - start;
        if (n > 0ul && text[start + n - 1ul] == '\r') n--;
        if (i < len) i++; /* salta '\n' */
        if (n == 0ul || text[start] == '#') continue;
        if (n >= sizeof(line)) n = sizeof(line) - 1ul; /* linea demasiado larga: se trunca */
        memcpy(line, text + start, n);
        line[n] = '\0';
        if (memchr(line, '\0', n) != NULL) continue; /* bytes nulos dentro de la linea: se ignora */
        handle_line(out, line, &haveVersion, &haveFormat);
    }
    return haveFormat && out->format == 2 && haveVersion && out->fileCount > 0;
}

const UPDM_FILE* UpdM_FindFile(const UPD_MANIFEST* m, const char* name) {
    int i;
    if (m == NULL || name == NULL) return NULL;
    for (i = 0; i < m->fileCount; i++) {
        if (strcmp(m->files[i].name, name) == 0) return &m->files[i];
    }
    return NULL;
}

static int lang_has_content(const UPDM_LANG* L) {
    return L->title[0] != '\0' || L->hlCount > 0 || L->itemCount > 0;
}

const UPDM_LANG* UpdM_Lang(const UPD_MANIFEST* m, int lang) {
    if (lang >= 0 && lang < UPDM_LANGS && lang_has_content(&m->lang[lang])) return &m->lang[lang];
    if (lang_has_content(&m->lang[0])) return &m->lang[0];
    return &m->lang[1];
}

unsigned long UpdM_TotalSize(const UPD_MANIFEST* m) {
    unsigned long t = 0ul;
    int i;
    for (i = 0; i < m->fileCount; i++) t += m->files[i].size;
    return t;
}

int UpdM_CanUpdateFrom(const UPD_MANIFEST* m, const char* installed) {
    if (UpdM_CompareVersions(m->version, installed) <= 0) return 0; /* nunca downgrade ni reinstalar */
    if (m->minFrom[0] != '\0' && UpdM_CompareVersions(installed, m->minFrom) < 0) return 0;
    return 1;
}

int UpdM_HasBadge(const UPD_MANIFEST* m, const char* id) {
    int i;
    for (i = 0; i < m->badgeCount; i++) if (strcmp(m->badges[i], id) == 0) return 1;
    return 0;
}
