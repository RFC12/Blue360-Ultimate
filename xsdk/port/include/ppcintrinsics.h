/* Equivalentes GCC de las intrinsecas PowerPC del compilador del XDK que usa Blue360 (port a xsdk). */
#ifndef BLUE360_XSDK_PPCINTRINSICS_H
#define BLUE360_XSDK_PPCINTRINSICS_H
#define __lwsync()        __asm__ __volatile__("lwsync" ::: "memory")
#define __sync()          __asm__ __volatile__("sync" ::: "memory")
#define __isync()         __asm__ __volatile__("isync" ::: "memory")
#define __eieio()         __asm__ __volatile__("eieio" ::: "memory")
#define __dcbst(off, p)   __asm__ __volatile__("dcbst %0,%1" :: "b"(off), "r"(p) : "memory")
#define __dcbf(off, p)    __asm__ __volatile__("dcbf %0,%1" :: "b"(off), "r"(p) : "memory")
#define __emit(word)      __asm__ __volatile__(".long %0" :: "i"(word))
#endif
