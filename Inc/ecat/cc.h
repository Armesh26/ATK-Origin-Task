/**
 * @file cc.h
 * @brief Compiler/platform macros for SOES (STM32 bare-metal).
 */

#ifndef CC_H
#define CC_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#ifndef MIN
#define MIN(a,b) (((a)<(b))?(a):(b))
#endif

#ifndef MAX
#define MAX(a,b) (((a)>(b))?(a):(b))
#endif

#define CC_PACKED_BEGIN
#define CC_PACKED_END
#define CC_PACKED __attribute__((packed))
#define CC_ALIGNED(n) __attribute__((aligned(n)))

#define CC_ASSERT(exp) ((void)((exp) ? 0 : (__builtin_trap(), 0)))
#define CC_STATIC_ASSERT(exp, msg) _Static_assert(exp, msg)

#define CC_SWAP32(x) __builtin_bswap32(x)
#define CC_SWAP16(x) __builtin_bswap16(x)

#define CC_ATOMIC_SET(var,val) __atomic_store_n(&var,val,__ATOMIC_SEQ_CST)
#define CC_ATOMIC_GET(var) __atomic_load_n(&var,__ATOMIC_SEQ_CST)
#define CC_ATOMIC_ADD(var,val) __atomic_add_fetch(&var,val,__ATOMIC_SEQ_CST)
#define CC_ATOMIC_SUB(var,val) __atomic_sub_fetch(&var,val,__ATOMIC_SEQ_CST)
#define CC_ATOMIC_AND(var,val) __atomic_and_fetch(&var,val,__ATOMIC_SEQ_CST)
#define CC_ATOMIC_OR(var,val) __atomic_or_fetch(&var,val,__ATOMIC_SEQ_CST)

/* ARM Cortex-M is little-endian */
#define htoes(x) ((uint16_t)(x))
#define htoel(x) ((uint32_t)(x))
#define etohs(x) ((uint16_t)(x))
#define etohl(x) ((uint32_t)(x))
#define EC_LITTLE_ENDIAN

#define DPRINT(...) ((void)0)

#endif /* CC_H */
