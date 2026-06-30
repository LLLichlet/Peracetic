#ifndef MODERNC_FMT_H
#define MODERNC_FMT_H

#include "int.h"
#include "str.h"

#define STDINFD  0
#define STDOUTFD 1
#define ERRORFD  2

i32 print(u32 fd, String_View s);

#endif
