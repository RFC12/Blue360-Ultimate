/*
 * Plugin de PRUEBA de Blue360 Ultimate compilado con xsdk (sin el XDK de Microsoft).
 *
 * Objetivo: comprobar en una consola RGH real que xsdk genera un plugin que DashLaunch carga y mantiene vivo entre
 * juegos. No toca USB, Bluetooth ni XInput: solo escribe un registro y muestra un aviso.
 *
 *  - Hdd1:\blue360_xsdk_prueba.log   una linea al cargar y un latido cada 10 s (sobrevive a cambios de juego)
 *  - Aviso en pantalla (XNotify) a los ~15 s: "Blue360 xsdk: plugin de prueba OK"
 *  - Hdd1:\blue360_xsdk_parar.txt    si existe, el plugin se descarga solo (plugin_main vuelve)
 *
 * Reglas de plugin de xsdk (docs/GUIDE.md "Plugins"): sin coma flotante ni VMX, sin malloc/stdio.
 */
#include <stdint.h>

#include "xsdk/kernel.h"
#include "xsdk/plugin.h"

#define LOG_PATH  "\\Device\\Harddisk0\\Partition1\\blue360_xsdk_prueba.log"
#define STOP_PATH "\\Device\\Harddisk0\\Partition1\\blue360_xsdk_parar.txt"

#define XAM_ORD_XNOTIFY_QUEUE_UI 656u /* xam.xex 0x290 (xenia xam_table.inc), el mismo que usa Blue360 */
#define XNOTIFY_TYPE_GENERIC     14u  /* el tipo que usa src/bt360_xinput.c */

/* La consola usa UTF-16 big-endian: se arma a mano porque wchar_t de GCC mide 4 bytes. */
typedef void (*xnotify_queue_ui_fn)(uint32_t type, uint32_t user_index, uint64_t priority, const uint16_t *text,
				    uint64_t context);

static void sleep_ms(uint32_t ms)
{
	const int64_t interval = -(int64_t)ms * 10000; /* relativo, en unidades de 100 ns */
	KeDelayExecutionThread(0, 0, &interval);
}

static int file_exists(const char *path)
{
	ANSI_STRING name;
	OBJECT_ATTRIBUTES attributes;
	FILE_NETWORK_OPEN_INFORMATION info;
	uint16_t length = 0;
	while (path[length] != '\0')
		length++;
	name.length = length;
	name.maximum_length = (uint16_t)(length + 1);
	name.pointer = path;
	attributes.root_directory = 0;
	attributes.name = &name;
	attributes.attributes = 0x40; /* OBJ_CASE_INSENSITIVE */
	return NtQueryFullAttributesFile(&attributes, &info) >= 0;
}

static void show_toast(const char *ascii)
{
	static uint16_t text[96];
	HANDLE xam = 0;
	void *fn = 0;
	uint32_t i;
	if (XexGetModuleHandle("xam.xex", &xam) != 0 || xam == 0) {
		xsdk_plugin_log("xam.xex no encontrado: sin aviso en pantalla");
		return;
	}
	if (XexGetProcedureAddress(xam, XAM_ORD_XNOTIFY_QUEUE_UI, &fn) < 0 || fn == 0) {
		xsdk_plugin_log("XNotifyQueueUI (ord %u) no encontrado", XAM_ORD_XNOTIFY_QUEUE_UI);
		return;
	}
	for (i = 0; ascii[i] != '\0' && i < sizeof(text) / sizeof(text[0]) - 1; i++)
		text[i] = (uint16_t)(unsigned char)ascii[i];
	text[i] = 0;
	((xnotify_queue_ui_fn)fn)(XNOTIFY_TYPE_GENERIC, 0xFF, 2, text, 0);
	xsdk_plugin_log("aviso XNotify enviado");
}

void plugin_main(HANDLE module)
{
	uint32_t beat = 0;
	xsdk_plugin_log_open(LOG_PATH);
	xsdk_plugin_log("==== Blue360 xsdk: plugin de prueba cargado (modulo 0x%08X)", (unsigned)module);

	sleep_ms(15000); /* deja que el dashboard y XAM terminen de arrancar */
	show_toast("Blue360 xsdk: plugin de prueba OK");

	for (;;) {
		if (file_exists(STOP_PATH)) {
			xsdk_plugin_log("encontrado blue360_xsdk_parar.txt: el plugin se descarga");
			return; /* devolver descarga el plugin (xsdk src/plugin.c) */
		}
		beat++;
		xsdk_plugin_log("latido %u (vivo %u s)", (unsigned)beat, (unsigned)(15 + beat * 10));
		sleep_ms(10000);
	}
}
