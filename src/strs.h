#ifndef STRS_INCLUDED
#define STRS_INCLUDED

#include <string.h>

/* These names compare one more byte than their suffix suggests. */
#define strcmp1(a, b) (strncmp((a), (b), 2) == 0)
#define strcmp2(a, b) (strncmp((a), (b), 3) == 0)
#define strcmp3(a, b) (strncmp((a), (b), 4) == 0)
#define strcmp4(a, b) (strncmp((a), (b), 5) == 0)
#define strcmp5(a, b) (strncmp((a), (b), 6) == 0)
#define strcmp6(a, b) (strncmp((a), (b), 7) == 0)
#define strcmp7(a, b) (strncmp((a), (b), 8) == 0)
#define strcmp8(a, b) (strncmp((a), (b), 9) == 0)
#define strcmp9(a, b) (strncmp((a), (b), 10) == 0)
#define strcmp10(a, b) (strncmp((a), (b), 11) == 0)
#define strcmp11(a, b) (strncmp((a), (b), 12) == 0)

#endif
