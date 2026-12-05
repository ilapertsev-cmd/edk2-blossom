#ifndef __SYS_TYPES_H_
#define __SYS_TYPES_H_

struct passwd;
#include "../stdint.h"
//#include <stdint.h>

typedef uint8_t u_int8_t;
typedef uint16_t u_int16_t;
typedef uint32_t u_int32_t;
typedef uint64_t u_int64_t;

#ifndef NULL
	#define NULL	0
#endif

#ifdef __cplusplus
#define BOOL		bool
#define TRUE		true
#define FALSE		false
#else
#define BOOL		int
#ifndef UEFI_BUILD
#ifndef TRUE
#define	TRUE		1
#define FALSE		0
#endif
#endif
#define true		1
#define false		0

#endif


#define time_t		long

#endif