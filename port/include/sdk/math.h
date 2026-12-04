/* PC build only: found before extern/sdk/libc. The C library's math.h reads and writes the words of a
 * double through __HI and __LO, and its __LO (__HI with little-endian memory) chooses between two lvalues
 * with a conditional expression, which the original compiler accepts as the target of an assignment and
 * C does not. The same choice is made here on the address, which C accepts; what is read or written is
 * the same word. */
#include_next <math.h>

#if !defined(PORT_SDK_MATH) && !defined(__MWERKS__)
#define PORT_SDK_MATH
#undef __HI
#undef __LO
#undef __UHI
#undef __ULO
#ifdef __IEEE_LITTLE_ENDIAN
#define __HI(x) (*(sizeof(x) == 8 ? 1 + (_INT32 *)&x : (_INT32 *)&x))
#define __LO(x) (*(_INT32 *)&x)
#define __UHI(x) (*(sizeof(x) == 8 ? 1 + (_UINT32 *)&x : (_UINT32 *)&x))
#define __ULO(x) (*(_UINT32 *)&x)
#else
#define __LO(x) (*(sizeof(x) == 8 ? 1 + (_INT32 *)&x : (_INT32 *)&x))
#define __HI(x) (*(_INT32 *)&x)
#define __ULO(x) (*(sizeof(x) == 8 ? 1 + (_UINT32 *)&x : (_UINT32 *)&x))
#define __UHI(x) (*(_UINT32 *)&x)
#endif
#endif
