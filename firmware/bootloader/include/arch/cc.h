#ifndef SMIB_LWIP_ARCH_CC_H
#define SMIB_LWIP_ARCH_CC_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef int sys_prot_t;

#define BYTE_ORDER                  LITTLE_ENDIAN

#define LWIP_PLATFORM_BYTESWAP      0
#define LWIP_RAND()                 ((u32_t)rand())

#define LWIP_NO_STDINT_H            0
#define LWIP_NO_INTTYPES_H          0
#define LWIP_NO_LIMITS_H            0

#define LWIP_PLATFORM_DIAG(x)       do { } while (0)
#define LWIP_PLATFORM_ASSERT(x)     do { } while (1)

#define PACK_STRUCT_FIELD(x)        x
#define PACK_STRUCT_STRUCT          __attribute__((packed))
#define PACK_STRUCT_BEGIN
#define PACK_STRUCT_END

#define SYS_ARCH_DECL_PROTECT(x)    sys_prot_t x
#define SYS_ARCH_PROTECT(x)         do { (x) = 0; } while (0)
#define SYS_ARCH_UNPROTECT(x)       do { (void)(x); } while (0)

#endif
