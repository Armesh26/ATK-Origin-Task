/**
 * @file async_result.h
 * @brief Common async operation result and callback types.
 *
 * All drivers use non-blocking patterns: initiate → callback on completion.
 */

#ifndef ASYNC_RESULT_H
#define ASYNC_RESULT_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ASYNC_OK = 0,
    ASYNC_BUSY,       /* Operation in progress */
    ASYNC_TIMEOUT,
    ASYNC_ERR_NACK,   /* I2C NACK, etc. */
    ASYNC_ERR_PARAM,
    ASYNC_ERR_HW,
    ASYNC_ERR_COUNT
} async_result_t;

/* Generic completion callback: (context, result) */
typedef void (*async_cb_fn)(void *ctx, async_result_t result);

#endif /* ASYNC_RESULT_H */
