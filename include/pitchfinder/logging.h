#ifndef PITCHFINDER_LOGGING_H
#define PITCHFINDER_LOGGING_H

#ifdef PITCHFINDER_HAS_JNI
#include <android/log.h>

#define LOGV(...)                                                              \
  ((void)__android_log_print(ANDROID_LOG_VERBOSE, "pitchfinder", __VA_ARGS__))

#else

#define LOGV(...)

#endif

#endif
