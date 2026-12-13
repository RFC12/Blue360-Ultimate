/*
 * Funciones de "xapi" (la biblioteca de usuario del XDK) que usa el plugin de Blue360, reimplementadas sobre
 * exports del kernel para compilar con xsdk sin el XDK. Solo lo que Blue360 necesita, con el comportamiento que
 * el codigo de src/ espera:
 *   GetTickCount, Sleep, GetLastError/SetLastError, CloseHandle, ResumeThread, SetThreadPriority,
 *   XSetThreadProcessor, XapiThreadStartup, FindFirstFileA/FindNextFileA/FindClose, strcpy_s, vsnprintf.
 *
 * Nada de esto se llama desde una DPC: son llamadas de los hilos de sistema del plugin (PASSIVE_LEVEL).
 * Se compila sin coma flotante, como el resto del plugin.
 */
#include <xtl.h>
#include "krnl_usbd.h"

/* --- Exports del kernel que usa este archivo (ordinales en xsdk/port/imports_blue360.txt e imports de xsdk) --- */
NTSTATUS  NtOpenFile(PHANDLE FileHandle, ULONG DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes,
                     PIO_STATUS_BLOCK IoStatusBlock, ULONG ShareAccess, ULONG OpenOptions);
NTSTATUS  NtQueryDirectoryFile(HANDLE FileHandle, HANDLE Event, PVOID ApcRoutine, PVOID ApcContext,
                               PIO_STATUS_BLOCK IoStatusBlock, PVOID FileInformation, ULONG Length,
                               PANSI_STRING FileName, BOOLEAN RestartScan);
NTSTATUS  NtResumeThread(HANDLE ThreadHandle, PULONG SuspendCount);
NTSTATUS  ObReferenceObjectByHandle(HANDLE Handle, PVOID ObjectType, PVOID* Object);
VOID      ObDereferenceObject(PVOID Object);
NTSTATUS  KeSetAffinityThread(PVOID Thread, ULONG Affinity, PULONG PreviousAffinity);
LONG      KeSetBasePriorityThread(PVOID Thread, LONG Increment);
ULONGLONG KeQueryInterruptTime(VOID);
VOID      ExTerminateThread(ULONG ExitStatus);
extern PVOID ExThreadObjectType; /* variable del kernel: el import es un puntero al objeto tipo "hilo" */

/* --- Tiempo ------------------------------------------------------------------------------- */
DWORD GetTickCount(VOID)
{
    /* Tiempo de interrupcion: unidades de 100 ns desde el arranque, como el GetTickCount de xapi */
    return (DWORD)(KeQueryInterruptTime() / 10000u);
}

VOID Sleep(DWORD ms)
{
    LARGE_INTEGER_K interval;
    interval.QuadPart = -(LONGLONG)ms * 10000;
    KeDelayExecutionThread(UserMode, FALSE, &interval);
}

/* --- Errores ------------------------------------------------------------------------------ */
static DWORD g_lastError = ERROR_SUCCESS; /* solo lo usa la busqueda de archivos del hilo de musica */
DWORD GetLastError(VOID)        { return g_lastError; }
VOID  SetLastError(DWORD err)   { g_lastError = err; }

BOOL CloseHandle(HANDLE h)
{
    return NT_SUCCESS(NtClose(h)) ? TRUE : FALSE;
}

/* --- Hilos -------------------------------------------------------------------------------- */
VOID XapiThreadStartup(PTHREAD_START_FN_K StartRoutine, PVOID StartContext)
{
    StartRoutine(StartContext);
    ExTerminateThread(0);
}

DWORD ResumeThread(HANDLE thread)
{
    ULONG previous = 0;
    if (!NT_SUCCESS(NtResumeThread(thread, &previous))) {
        return (DWORD)-1;
    }
    return previous;
}

static PVOID thread_object(HANDLE thread)
{
    PVOID obj = NULL;
    if (!NT_SUCCESS(ObReferenceObjectByHandle(thread, ExThreadObjectType, &obj))) {
        return NULL;
    }
    return obj;
}

BOOL SetThreadPriority(HANDLE thread, int priority)
{
    PVOID obj = thread_object(thread);
    if (obj == NULL) return FALSE;
    KeSetBasePriorityThread(obj, priority);
    ObDereferenceObject(obj);
    return TRUE;
}

DWORD XSetThreadProcessor(HANDLE thread, DWORD hardwareThread)
{
    ULONG previous = 0;
    DWORD i;
    PVOID obj;
    if (hardwareThread > 5u) return (DWORD)-1;
    obj = thread_object(thread);
    if (obj == NULL) return (DWORD)-1;
    KeSetAffinityThread(obj, 1ul << hardwareThread, &previous);
    ObDereferenceObject(obj);
    for (i = 0; i < 6u; i++) {
        if (previous & (1ul << i)) return i;
    }
    return 0;
}

/* --- Busqueda de archivos (hilo de musica) ------------------------------------------------- */
/* FILE_DIRECTORY_INFORMATION del kernel de Xbox 360 (xenia src/xenia/kernel/xfile.h) */
typedef struct _FILE_DIR_INFO_K {
    ULONG     NextEntryOffset;
    ULONG     FileIndex;
    ULONGLONG CreationTime;
    ULONGLONG LastAccessTime;
    ULONGLONG LastWriteTime;
    ULONGLONG ChangeTime;
    ULONGLONG EndOfFile;
    ULONGLONG AllocationSize;
    ULONG     FileAttributes;
    ULONG     FileNameLength;
    CHAR      FileName[1];
} FILE_DIR_INFO_K;

#define FIND_SLOTS     8u   /* busquedas abiertas a la vez: la musica recorre 3 niveles de carpetas */
#define FIND_MASK_MAX  64u
#define FIND_BUF_BYTES 640u

typedef struct _FIND_SLOT {
    BOOL        used;
    HANDLE      dir;
    ANSI_STRING mask;
    CHAR        maskText[FIND_MASK_MAX];
    ULONGLONG   buf[FIND_BUF_BYTES / sizeof(ULONGLONG)]; /* alineado a 8 */
} FIND_SLOT;

static FIND_SLOT g_find[FIND_SLOTS];
static ULONG     g_findLock = 0;

static VOID filetime(FILETIME* ft, ULONGLONG t)
{
    ft->dwLowDateTime  = (DWORD)t;
    ft->dwHighDateTime = (DWORD)(t >> 32);
}

/* Lee la siguiente entrada; TRUE y data relleno si hay una. */
static BOOL find_next(FIND_SLOT* s, BOOL restart, LPWIN32_FIND_DATAA data)
{
    IO_STATUS_BLOCK iosb;
    FILE_DIR_INFO_K* info = (FILE_DIR_INFO_K*)s->buf;
    ULONG n;
    NTSTATUS st;
    memset(&iosb, 0, sizeof(iosb));
    memset(s->buf, 0, sizeof(s->buf));
    st = NtQueryDirectoryFile(s->dir, NULL, NULL, NULL, &iosb, s->buf, sizeof(s->buf) - 1u,
                              restart ? &s->mask : NULL, restart);
    if (!NT_SUCCESS(st)) {
        SetLastError(ERROR_NO_MORE_FILES);
        return FALSE;
    }
    memset(data, 0, sizeof(*data));
    data->dwFileAttributes = info->FileAttributes;
    filetime(&data->ftCreationTime, info->CreationTime);
    filetime(&data->ftLastAccessTime, info->LastAccessTime);
    filetime(&data->ftLastWriteTime, info->LastWriteTime);
    data->nFileSizeHigh = (DWORD)(info->EndOfFile >> 32);
    data->nFileSizeLow  = (DWORD)info->EndOfFile;
    n = info->FileNameLength;
    if (n > sizeof(s->buf) - offsetof(FILE_DIR_INFO_K, FileName)) n = sizeof(s->buf) - offsetof(FILE_DIR_INFO_K, FileName);
    if (n >= MAX_PATH) n = MAX_PATH - 1u;
    memcpy(data->cFileName, info->FileName, n);
    data->cFileName[n] = '\0';
    return TRUE;
}

HANDLE FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA data)
{
    CHAR dirPath[MAX_PATH];
    const CHAR* slash = NULL;
    const CHAR* p;
    ANSI_STRING dirName;
    OBJECT_ATTRIBUTES oa;
    IO_STATUS_BLOCK iosb;
    FIND_SLOT* s = NULL;
    size_t dirLen, maskLen;
    KIRQL irql;
    ULONG i;

    for (p = pattern; *p != '\0'; p++) if (*p == '\\') slash = p;
    if (slash == NULL) { SetLastError(ERROR_FILE_NOT_FOUND); return INVALID_HANDLE_VALUE; }
    dirLen  = (size_t)(slash - pattern);
    maskLen = strlen(slash + 1);
    if (dirLen == 0u || dirLen >= sizeof(dirPath) || maskLen == 0u || maskLen >= FIND_MASK_MAX) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }

    irql = KfAcquireSpinLock(&g_findLock);
    for (i = 0; i < FIND_SLOTS; i++) {
        if (!g_find[i].used) { s = &g_find[i]; s->used = TRUE; break; }
    }
    KfReleaseSpinLock(&g_findLock, irql);
    if (s == NULL) { SetLastError(ERROR_NO_MORE_FILES); return INVALID_HANDLE_VALUE; }

    memcpy(dirPath, pattern, dirLen);
    dirPath[dirLen] = '\0';
    memcpy(s->maskText, slash + 1, maskLen + 1u);
    RtlInitAnsiString(&s->mask, s->maskText);
    RtlInitAnsiString(&dirName, dirPath);
    oa.RootDirectory = NULL;
    oa.ObjectName    = &dirName;
    oa.Attributes    = OBJ_CASE_INSENSITIVE;
    if (!NT_SUCCESS(NtOpenFile(&s->dir, FILE_LIST_DIRECTORY | SYNCHRONIZE, &oa, &iosb,
                               FILE_SHARE_READ | FILE_SHARE_WRITE,
                               FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT))) {
        s->used = FALSE;
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    if (!find_next(s, TRUE, data)) {
        NtClose(s->dir);
        s->used = FALSE;
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)s;
}

BOOL FindNextFileA(HANDLE find, LPWIN32_FIND_DATAA data)
{
    FIND_SLOT* s = (FIND_SLOT*)find;
    if (find == INVALID_HANDLE_VALUE || s == NULL || !s->used) return FALSE;
    return find_next(s, FALSE, data);
}

BOOL FindClose(HANDLE find)
{
    FIND_SLOT* s = (FIND_SLOT*)find;
    if (find == INVALID_HANDLE_VALUE || s == NULL || !s->used) return FALSE;
    NtClose(s->dir);
    s->used = FALSE;
    return TRUE;
}

/* --- Cadenas --------------------------------------------------------------------------------- */
int strcpy_s(char* dst, size_t cap, const char* src)
{
    size_t n;
    if (dst == NULL || cap == 0u) return 22; /* EINVAL */
    if (src == NULL) { dst[0] = '\0'; return 22; }
    n = strlen(src);
    if (n >= cap) { dst[0] = '\0'; return 34; } /* ERANGE */
    memcpy(dst, src, n + 1u);
    return 0;
}

/* BTstack llama a vsnprintf (btstack_util.c): se usa el del kernel, que no necesita newlib ni coma flotante */
int vsnprintf(char* buf, size_t count, const char* fmt, va_list args)
{
    return RtlVsnprintf(buf, count, fmt, args);
}
