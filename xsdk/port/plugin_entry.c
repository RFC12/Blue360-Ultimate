/*
 * Arranque del plugin de Blue360 compilado con xsdk.
 *
 * Con el XDK, el cargador llama a DllMain (src/main.c), que crea el hilo de trabajo de Bluetooth y vuelve.
 * Con xsdk, la entrada del DLL la pone libxsdk_plugin.a (xsdk src/plugin.c): crea un hilo de sistema y llama a
 * plugin_main; si plugin_main vuelve, el plugin se DESCARGA. Por eso aqui se llama a DllMain igual que lo haria el
 * cargador y despues este hilo se queda dormido para siempre: el trabajo lo hacen los hilos que crea DllMain.
 */
#include <xtl.h>
#include "krnl_usbd.h"

BOOL APIENTRY DllMain(HANDLE hModule, DWORD dwReason, LPVOID lpReserved);

/* xsdk/plugin.h la declara con su HANDLE (uint32_t); en la ABI de la consola es el mismo registro de 32 bits. */
void plugin_main(unsigned long module);

void plugin_main(unsigned long module)
{
    LARGE_INTEGER_K forever;
    if (!DllMain((HANDLE)module, DLL_PROCESS_ATTACH, NULL)) {
        DbgPrint("BT360 xsdk: DllMain devolvio FALSE; el plugin se descarga\n");
        return;
    }
    forever.QuadPart = -(LONGLONG)3600 * 10000000; /* una hora, en bucle */
    for (;;) {
        KeDelayExecutionThread(KernelMode, FALSE, &forever);
    }
}
