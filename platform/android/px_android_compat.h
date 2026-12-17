// missing pthread calls for PhysX
// force included, third_party stays clean
#pragma once
#ifdef __ANDROID__
#include <pthread.h>

#ifndef PTHREAD_PRIO_PROTECT
#define PTHREAD_PRIO_PROTECT 2
#endif

// no pthread_cancel on android
#include <errno.h>
static inline int pthread_cancel(pthread_t) { return ENOSYS; }

// exists from api 28
#if __ANDROID_API__ < 28
static inline int pthread_mutexattr_setprotocol(pthread_mutexattr_t*, int) { return 0; }
#endif
static inline int pthread_mutexattr_setprioceiling(pthread_mutexattr_t*, int) { return 0; }
#endif
