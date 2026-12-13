#ifndef BLUE360_UPDATE_MANIFEST_H
#define BLUE360_UPDATE_MANIFEST_H

/*
 * Manifiesto de actualizacion v2 de Blue360 Ultimate (update2.txt, firmado en update2.sig).
 *
 * Codigo C89 portable, sin dependencias del XDK: se compila tal cual en la consola y en
 * tools/hosttest (gcc/clang/MSVC) para pruebas y fuzzing. No reserva memoria: todo vive
 * dentro de UPD_MANIFEST, con limites fijos; las lineas demasiado largas se truncan y las
 * desconocidas se ignoran (compatibilidad hacia adelante).
 *
 * Formato: texto UTF-8, una clave por linea, "clave=valor". Ver docs/ACTUALIZACIONES.md.
 *   format=2
 *   version=3.5.0
 *   channel=stable            (stable | beta)
 *   date=2026-12-13
 *   restart=1
 *   min_from=3.4.0            (version minima instalada desde la que se puede actualizar)
 *   file=plugin <bytes> <sha256-hex>
 *   file=manager <bytes> <sha256-hex>
 *   title.es=Titulo corto de la version
 *   hl.es=Titulo destacado|Descripcion del destacado      (hasta UPDM_MAX_HL)
 *   new.es=Novedad    imp.es=Mejora    fix.es=Correccion    known.es=Problema conocido
 *   badge=controls            (apartado del Manager con insignia NUEVO)
 *   hist=3.4.0|2026-12-01|Resumen de una version anterior
 * Idiomas: es, en, pt. Si falta el idioma pedido se usa es y luego en.
 */

#ifdef __cplusplus
extern "C" {
#endif

#define UPDM_LANGS          3   /* 0 = es, 1 = en, 2 = pt (mismo orden que manager/lang.h) */
#define UPDM_MAX_FILES      4
#define UPDM_MAX_ITEMS      24  /* entradas de lista (todas las categorias) por idioma */
#define UPDM_MAX_HL         3
#define UPDM_MAX_HIST       8
#define UPDM_MAX_BADGES     8
#define UPDM_TEXT           160 /* bytes por entrada, con el terminador */
#define UPDM_SHORT          48

#define UPDM_MAX_FILE_SIZE  (16ul * 1024ul * 1024ul)

typedef enum _UPDM_CAT {
    UPDM_CAT_NEW = 0,
    UPDM_CAT_IMPROVED,
    UPDM_CAT_FIXED,
    UPDM_CAT_KNOWN,
    UPDM_CAT_COUNT
} UPDM_CAT;

typedef struct _UPDM_FILE {
    char          name[16];    /* "plugin", "manager", ... */
    unsigned long size;
    unsigned char sha[32];
} UPDM_FILE;

typedef struct _UPDM_ITEM {
    unsigned char cat;         /* UPDM_CAT */
    char          text[UPDM_TEXT];
} UPDM_ITEM;

typedef struct _UPDM_HL {
    char title[UPDM_SHORT];
    char body[UPDM_TEXT];
} UPDM_HL;

typedef struct _UPDM_LANG {
    char      title[UPDM_TEXT];
    int       hlCount;
    UPDM_HL   hl[UPDM_MAX_HL];
    int       itemCount;
    UPDM_ITEM items[UPDM_MAX_ITEMS];
} UPDM_LANG;

typedef struct _UPDM_HIST {
    char version[16];
    char date[16];
    char summary[UPDM_TEXT];
} UPDM_HIST;

typedef struct _UPD_MANIFEST {
    int       format;          /* 2 */
    char      version[16];
    char      channel[12];     /* "stable" | "beta" */
    char      date[16];
    char      minFrom[16];
    int       restart;
    int       fileCount;
    UPDM_FILE files[UPDM_MAX_FILES];
    UPDM_LANG lang[UPDM_LANGS];
    int       histCount;
    UPDM_HIST hist[UPDM_MAX_HIST];
    int       badgeCount;
    char      badges[UPDM_MAX_BADGES][UPDM_SHORT];
} UPD_MANIFEST;

/* Analiza text[0..len). Devuelve 1 si el manifiesto es valido (format=2, version x.y.z y al menos
 * un archivo bien formado), 0 si no. Nunca lee fuera de text ni escribe fuera de *out. */
int UpdM_Parse(const char* text, unsigned long len, UPD_MANIFEST* out);

/* Compara versiones "x.y.z": >0 si a es mayor, 0 si iguales, <0 si menor. Basura cuenta como 0. */
int UpdM_CompareVersions(const char* a, const char* b);

/* Archivo por nombre, o NULL. */
const UPDM_FILE* UpdM_FindFile(const UPD_MANIFEST* m, const char* name);

/* Bloque de textos del idioma pedido, con respaldo es -> en. Nunca devuelve NULL. */
const UPDM_LANG* UpdM_Lang(const UPD_MANIFEST* m, int lang);

/* Suma de los tamanos de todos los archivos (para "Tamano de la descarga"). */
unsigned long UpdM_TotalSize(const UPD_MANIFEST* m);

/* 1 si se puede actualizar desde la version instalada: m->version > installed y installed >= min_from. */
int UpdM_CanUpdateFrom(const UPD_MANIFEST* m, const char* installed);

/* 1 si el manifiesto marca el apartado con insignia NUEVO. */
int UpdM_HasBadge(const UPD_MANIFEST* m, const char* id);

#ifdef __cplusplus
}
#endif

#endif /* BLUE360_UPDATE_MANIFEST_H */
