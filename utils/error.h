#ifndef A3_ERROR_H
#define A3_ERROR_H

typedef enum {
    OK = 0,
    EAGAIN,
    EBUSY,
    EINVAL,
    EWOULDBLOCK,
    ENODATA,
} dev_error_t;

#endif
