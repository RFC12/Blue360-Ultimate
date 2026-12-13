/* Stub minimo del XDK solo para comprobar sintaxis con gcc (no es el SDK) */
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int BOOL; typedef unsigned long DWORD; typedef unsigned short WORD; typedef unsigned char BYTE;
typedef void VOID; typedef unsigned int UINT; typedef void* HANDLE; typedef long LONG; typedef short SHORT;
typedef DWORD* PDWORD; typedef const char* LPCSTR; typedef void* LPVOID; typedef unsigned long ULONG;
#define TRUE 1
#define FALSE 0
#define WINAPI
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define GENERIC_READ 0x80000000ul
#define GENERIC_WRITE 0x40000000ul
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80
#define _TRUNCATE ((size_t)-1)
typedef struct { WORD wButtons; BYTE bLeftTrigger, bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; } XINPUT_GAMEPAD;
#define XINPUT_GAMEPAD_DPAD_UP 0x1
#define XINPUT_GAMEPAD_DPAD_DOWN 0x2
#define XINPUT_GAMEPAD_DPAD_LEFT 0x4
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x8
#define XINPUT_GAMEPAD_START 0x10
#define XINPUT_GAMEPAD_A 0x1000
#define XINPUT_GAMEPAD_B 0x2000
#define XINPUT_GAMEPAD_X 0x4000
#define XINPUT_GAMEPAD_Y 0x8000
DWORD GetTickCount(void);
HANDLE CreateFileA(LPCSTR, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
BOOL ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
BOOL WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
BOOL CloseHandle(HANDLE);
int _snprintf_s(char*, size_t, size_t, const char*, ...);
