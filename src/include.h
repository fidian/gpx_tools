// Any system-defined includes should be included from here only.
#ifndef GPX_TOOLS_INCLUDE_H
#define GPX_TOOLS_INCLUDE_H

#include "../config.h"

#include <ctype.h>
#include <expat.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// If you need to enable debugging, compile with -DGPX_DEBUG
#ifdef GPX_DEBUG
# define DEBUG(x) do { const char *debug_str = (x); \
	fprintf(stderr, "[%s %d] %s\n", __FILE__, __LINE__, \
	debug_str ? debug_str : "(null)"); } while (0)
#else
# define DEBUG(x) do { } while (0)
#endif

#endif
