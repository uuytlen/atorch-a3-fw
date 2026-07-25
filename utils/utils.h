#ifndef A3_UTILS_H
#define A3_UTILS_H

#define to_ptr(x) ((void*)(u32)(x))
#define fallthrough __attribute__((fallthrough))
#define pure __attribute__((pure))

#define hot __attribute__((hot))
#define cold __attribute__((cold))

#endif
