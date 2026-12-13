#ifndef BLUE360_UI_WHATSNEW_H
#define BLUE360_UI_WHATSNEW_H

/*
 * Pantalla "Novedades" de Blue360 Ultimate.
 *  - WN_MODE_AVAILABLE: hay una version nueva (A Actualizar, B Mas tarde, X Historial, Y Omitir esta version).
 *  - WN_MODE_INSTALLED: "Lo nuevo en esta version", una sola vez tras actualizar (A Continuar).
 * Solo usa la API de ui_d3d9.h; no depende de los estaticos de main.c.
 */
#include <xtl.h>
#include "update_manifest.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _WN_MODE { WN_MODE_AVAILABLE = 0, WN_MODE_INSTALLED } WN_MODE;

typedef enum _WN_ACTION {
    WN_ACT_NONE = 0,
    WN_ACT_UPDATE,   /* A en modo disponible */
    WN_ACT_LATER,    /* B: cerrar hasta la proxima vez que se abra el Manager */
    WN_ACT_SKIP,     /* Y: no volver a avisar de esta version */
    WN_ACT_CLOSE,    /* A/B en modo instalado */
    WN_ACT_MOVE      /* desplazamiento o cambio de vista (para el sonido de foco) */
} WN_ACTION;

/* La pantalla copia el manifiesto: m puede liberarse despues. */
VOID      Wn_Open(const UPD_MANIFEST* m, WN_MODE mode, const char* installedVersion);
VOID      Wn_Close(VOID);
BOOL      Wn_IsOpen(VOID);
WN_MODE   Wn_Mode(VOID);
WN_ACTION Wn_Input(const XINPUT_GAMEPAD* cur, const XINPUT_GAMEPAD* prev, DWORD nowTick);
VOID      Wn_Draw(int lang, DWORD nowTick); /* lang: 0 es, 1 en, 2 pt */

/* "Omitir esta version": se guarda en Hdd1:\blue360_skipver.txt */
BOOL      Wn_IsVersionSkipped(const char* version);
VOID      Wn_SkipVersion(const char* version);

#ifdef __cplusplus
}
#endif

#endif /* BLUE360_UI_WHATSNEW_H */
