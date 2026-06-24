#ifndef USE_VLD
#define USE_VLD

#ifdef _WIN32
// 开启后用于检测内存泄漏
// #define HAVE_VLD
#endif

#ifdef HAVE_VLD
#ifdef _DEBUG
#else
#ifndef VLD_FORCE_ENABLE
#define VLD_FORCE_ENABLE 1
#endif
#endif
#include "vld.h"
#endif

#endif  // USE_VLD