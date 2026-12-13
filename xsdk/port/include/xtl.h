/*
 * xtl.h de reemplazo para compilar el plugin de Blue360 con xsdk (GCC powerpc-xsdk-elf), SIN el XDK de Microsoft.
 *
 * Solo declara lo que usa el codigo de Blue360 (src/), con los valores publicos de Win32 / XInput y la misma
 * disposicion de memoria que el XDK (punteros y long de 32 bits, big-endian). Las estructuras del kernel
 * (OBJECT_ATTRIBUTES, KDPC_K, USB_TRB...) ya las define Blue360 en src/krnl_usbd.h, con asserts de desplazamiento.
 * Las funciones de "xapi" (GetTickCount, FindFirstFileA...) que no son exports del kernel se implementan sobre el
 * kernel en xsdk/port/xapi_compat.c.
 */
#ifndef BLUE360_XSDK_XTL_H
#define BLUE360_XSDK_XTL_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h> /* el xtl.h del XDK tambien la trae */

#ifdef __cplusplus
extern "C" {
#endif

/* --- Compilador: MSVC -> GCC ---------------------------------------------------------------- */
#ifndef __declspec
#define __declspec(x) __blue360_declspec_##x
#define __blue360_declspec_noinline __attribute__((noinline))
#define __blue360_declspec_align(n) __attribute__((aligned(n)))
#endif
#ifndef __forceinline
#define __forceinline __inline__ __attribute__((always_inline))
#endif
#define __inline __inline__
#define _TRUNCATE ((size_t)-1)
#define _countof(a) (sizeof(a) / sizeof((a)[0]))

/* --- Tipos Win32 (ILP32 big-endian, como el XDK) -------------------------------------------- */
typedef void            VOID;
typedef void*           PVOID;
typedef void*           LPVOID;
typedef const void*     LPCVOID;
typedef int             BOOL;
typedef BOOL*           PBOOL;
typedef unsigned char   BOOLEAN;
typedef unsigned char   BYTE;
typedef BYTE*           PBYTE;
typedef BYTE*           LPBYTE;
typedef unsigned char   UCHAR;
typedef UCHAR*          PUCHAR;
typedef char            CHAR;
typedef CHAR*           PCHAR;
typedef CHAR*           LPSTR;
typedef const CHAR*     LPCSTR;
typedef const CHAR*     PCSTR;
typedef unsigned short  WORD;
typedef WORD*           PWORD;
typedef unsigned short  USHORT;
typedef short           SHORT;
typedef unsigned short  WCHAR;   /* UTF-16 en la consola: wchar_t de GCC mide 4 bytes, no se usa */
typedef WCHAR*          PWCHAR;
typedef WCHAR*          LPWSTR;
typedef const WCHAR*    LPCWSTR;
typedef int             INT;
typedef unsigned int    UINT;
typedef long            LONG;
typedef LONG*           PLONG;
typedef unsigned long   ULONG;
typedef ULONG*          PULONG;
typedef unsigned long   DWORD;
typedef DWORD*          PDWORD;
typedef DWORD*          LPDWORD;
typedef long long       LONGLONG;
typedef unsigned long long ULONGLONG;
typedef ULONGLONG       QWORD;
typedef unsigned long   ULONG_PTR;
typedef long            LONG_PTR;
typedef ULONG_PTR       SIZE_T;
typedef ULONG_PTR       DWORD_PTR;
typedef long            HRESULT;
typedef void*           HANDLE;
typedef HANDLE*         PHANDLE;
typedef long            NTSTATUS_XTL;
typedef float           FLOAT;

#define VOID void
#define CONST const
#define TRUE  1
#define FALSE 0
#ifndef NULL
#define NULL ((void*)0)
#endif
#define WINAPI
#define APIENTRY
#define CALLBACK
#define IN
#define OUT
#define OPTIONAL

#define S_OK    ((HRESULT)0)
#define E_FAIL  ((HRESULT)0x80004005L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr)    (((HRESULT)(hr)) < 0)

#define MAX_PATH 260
#define INFINITE 0xFFFFFFFFu
#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)

#define ERROR_SUCCESS              0L
#define ERROR_FILE_NOT_FOUND       2L
#define ERROR_NO_MORE_FILES        18L
#define ERROR_DEVICE_NOT_CONNECTED 1167L

#define DLL_PROCESS_DETACH 0
#define DLL_PROCESS_ATTACH 1
#define DLL_THREAD_ATTACH  2
#define DLL_THREAD_DETACH  3

#define THREAD_PRIORITY_LOWEST       (-2)
#define THREAD_PRIORITY_BELOW_NORMAL (-1)
#define THREAD_PRIORITY_NORMAL       0
#define THREAD_PRIORITY_ABOVE_NORMAL 1
#define THREAD_PRIORITY_HIGHEST      2
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define CREATE_SUSPENDED 0x00000004

/* --- Acceso a archivos (valores de winnt.h / ntioapi.h). STATUS_*, OBJ_* y FILE_OPEN* de NT los define
 *     src/krnl_usbd.h, igual que con el XDK real. ---------------------------------------------- */
#define DELETE                   0x00010000L
#define SYNCHRONIZE              0x00100000L
#define GENERIC_READ             0x80000000L
#define GENERIC_WRITE            0x40000000L
#define GENERIC_EXECUTE          0x20000000L
#define GENERIC_ALL              0x10000000L
#define FILE_READ_DATA           0x0001
#define FILE_LIST_DIRECTORY      0x0001
#define FILE_WRITE_DATA          0x0002
#define FILE_APPEND_DATA         0x0004
#define FILE_READ_ATTRIBUTES     0x0080
#define FILE_WRITE_ATTRIBUTES    0x0100
#define FILE_GENERIC_READ        0x00120089L
#define FILE_GENERIC_WRITE       0x00120116L
#define FILE_SHARE_READ          0x00000001
#define FILE_SHARE_WRITE         0x00000002
#define FILE_SHARE_DELETE        0x00000004
#define FILE_ATTRIBUTE_READONLY  0x00000001
#define FILE_ATTRIBUTE_HIDDEN    0x00000002
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010
#define FILE_ATTRIBUTE_NORMAL    0x00000080
#define FILE_DIRECTORY_FILE           0x00000001
#define FILE_DELETE_ON_CLOSE          0x00001000
#define FILE_WRITE_TO_END_OF_FILE     0xFFFFFFFF
#define FILE_USE_FILE_POINTER_POSITION 0xFFFFFFFE

#define STATUS_PENDING            ((long)0x00000103L)
#define STATUS_UNSUCCESSFUL       ((long)0xC0000001L)
#define STATUS_INVALID_PARAMETER  ((long)0xC000000DL)
#define STATUS_NO_MEMORY          ((long)0xC0000017L)
#define STATUS_NO_SUCH_FILE       ((long)0xC000000FL)
#define STATUS_OBJECT_NAME_NOT_FOUND ((long)0xC0000034L)
#ifndef NT_SUCCESS
#define NT_SUCCESS(Status)        (((long)(Status)) >= 0)
#endif

typedef enum _EVENT_TYPE { NotificationEvent = 0, SynchronizationEvent = 1 } EVENT_TYPE;
typedef enum _KWAIT_REASON_K { Executive = 0 } KWAIT_REASON_K;
#define KernelMode 0
#define UserMode   1

typedef struct _LIST_ENTRY { struct _LIST_ENTRY* Flink; struct _LIST_ENTRY* Blink; } LIST_ENTRY, *PLIST_ENTRY;

typedef struct _FILETIME { DWORD dwLowDateTime; DWORD dwHighDateTime; } FILETIME, *PFILETIME;

typedef struct _WIN32_FIND_DATAA {
    DWORD    dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD    nFileSizeHigh;
    DWORD    nFileSizeLow;
    DWORD    dwReserved0;
    DWORD    dwReserved1;
    CHAR     cFileName[MAX_PATH];
    CHAR     cAlternateFileName[14];
} WIN32_FIND_DATAA, *PWIN32_FIND_DATAA, *LPWIN32_FIND_DATAA;
typedef WIN32_FIND_DATAA WIN32_FIND_DATA;
typedef LPWIN32_FIND_DATAA LPWIN32_FIND_DATA;

/* --- XInput (valores publicos de xinput.h) -------------------------------------------------- */
#define XUSER_MAX_COUNT 4
#define XUSER_INDEX_ANY 0x000000FF
#define XINPUT_GAMEPAD_DPAD_UP        0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN      0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT      0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT     0x0008
#define XINPUT_GAMEPAD_START          0x0010
#define XINPUT_GAMEPAD_BACK           0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB     0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB    0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER  0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_BIGBUTTON      0x0400
#define XINPUT_GAMEPAD_A              0x1000
#define XINPUT_GAMEPAD_B              0x2000
#define XINPUT_GAMEPAD_X              0x4000
#define XINPUT_GAMEPAD_Y              0x8000
#define XINPUT_DEVTYPE_GAMEPAD        0x01
#define XINPUT_DEVSUBTYPE_GAMEPAD     0x01
#define XINPUT_FLAG_GAMEPAD           0x00000001
#define XINPUT_FLAG_ANYDEVICE         0x000000FF

/* Codigos de tecla virtuales del mando (XInputGetKeystroke; mismos valores que xinput.h de Windows) */
#define VK_PAD_A                0x5800
#define VK_PAD_B                0x5801
#define VK_PAD_X                0x5802
#define VK_PAD_Y                0x5803
#define VK_PAD_RSHOULDER        0x5804
#define VK_PAD_LSHOULDER        0x5805
#define VK_PAD_LTRIGGER         0x5806
#define VK_PAD_RTRIGGER         0x5807
#define VK_PAD_DPAD_UP          0x5810
#define VK_PAD_DPAD_DOWN        0x5811
#define VK_PAD_DPAD_LEFT        0x5812
#define VK_PAD_DPAD_RIGHT       0x5813
#define VK_PAD_START            0x5814
#define VK_PAD_BACK             0x5815
#define VK_PAD_LTHUMB_PRESS     0x5816
#define VK_PAD_RTHUMB_PRESS     0x5817
#define VK_PAD_LTHUMB_UP        0x5820
#define VK_PAD_LTHUMB_DOWN      0x5821
#define VK_PAD_LTHUMB_RIGHT     0x5822
#define VK_PAD_LTHUMB_LEFT      0x5823
#define VK_PAD_RTHUMB_UP        0x5830
#define VK_PAD_RTHUMB_DOWN      0x5831
#define VK_PAD_RTHUMB_RIGHT     0x5832
#define VK_PAD_RTHUMB_LEFT      0x5833

typedef struct _XINPUT_GAMEPAD {
    WORD  wButtons;
    BYTE  bLeftTrigger;
    BYTE  bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
} XINPUT_GAMEPAD, *PXINPUT_GAMEPAD;
typedef struct _XINPUT_STATE {
    DWORD          dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
} XINPUT_STATE, *PXINPUT_STATE;
typedef struct _XINPUT_VIBRATION {
    WORD wLeftMotorSpeed;
    WORD wRightMotorSpeed;
} XINPUT_VIBRATION, *PXINPUT_VIBRATION;
typedef struct _XINPUT_CAPABILITIES {
    BYTE             Type;
    BYTE             SubType;
    WORD             Flags;
    XINPUT_GAMEPAD   Gamepad;
    XINPUT_VIBRATION Vibration;
} XINPUT_CAPABILITIES, *PXINPUT_CAPABILITIES;

typedef char blue360_xtl_assert_gamepad[(sizeof(XINPUT_GAMEPAD) == 12) ? 1 : -1];
typedef char blue360_xtl_assert_state[(sizeof(XINPUT_STATE) == 16) ? 1 : -1];
typedef char blue360_xtl_assert_find[(sizeof(WIN32_FIND_DATAA) == 320) ? 1 : -1];

/* --- Atomicas (MSVC Interlocked* -> builtins de GCC, con barrera completa) ------------------- */
static __inline__ LONG InterlockedIncrement(volatile LONG* p)            { return __atomic_add_fetch(p, 1, __ATOMIC_SEQ_CST); }
static __inline__ LONG InterlockedDecrement(volatile LONG* p)            { return __atomic_sub_fetch(p, 1, __ATOMIC_SEQ_CST); }
static __inline__ LONG InterlockedExchange(volatile LONG* p, LONG v)     { return __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST); }
static __inline__ LONG InterlockedExchangeAdd(volatile LONG* p, LONG v)  { return __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST); }
static __inline__ LONG InterlockedCompareExchange(volatile LONG* p, LONG xchg, LONG cmp) {
    __atomic_compare_exchange_n(p, &cmp, xchg, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return cmp;
}

/* --- Funciones de xapi reimplementadas sobre el kernel (xsdk/port/xapi_compat.c) ------------- */
DWORD  GetTickCount(VOID);
DWORD  GetLastError(VOID);
VOID   SetLastError(DWORD err);
VOID   Sleep(DWORD ms);
DWORD  ResumeThread(HANDLE thread);
BOOL   SetThreadPriority(HANDLE thread, int priority);
BOOL   CloseHandle(HANDLE h);
HANDLE FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA data);
BOOL   FindNextFileA(HANDLE find, LPWIN32_FIND_DATAA data);
BOOL   FindClose(HANDLE find);
DWORD  XSetThreadProcessor(HANDLE thread, DWORD hardwareThread);
int    strcpy_s(char* dst, size_t cap, const char* src);
/* Arranque de hilos de xapi: ExCreateThread(..., XapiThreadStartup, rutina, contexto, ...) */
VOID   XapiThreadStartup(VOID (*start)(PVOID), PVOID context);
#define FindFirstFile FindFirstFileA
#define FindNextFile  FindNextFileA

/* --- printf del kernel (exports _snprintf / _vsnprintf de xboxkrnl) -------------------------- */
int _snprintf(char* buf, size_t count, const char* fmt, ...);
int _vsnprintf(char* buf, size_t count, const char* fmt, va_list args);

#ifdef __cplusplus
}
#endif

#endif /* BLUE360_XSDK_XTL_H */
