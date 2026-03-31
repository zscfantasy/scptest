/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexType.h
**
** 描述:    声明了OSAC类型定义
**
** 设计注记:
**
** 作者:
**     王震, 2017年9月开始编写本文件
**
** 更改历史:
**    2017年9月17日  创建本文件
**    $Revision$
**    $Date$
**    $Author$
**    $Log$
**
**-----------------------------------------------------------
*/
#ifndef __INCapexTypeh
#define __INCapexTypeh

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <limits.h>
#include <stdint.h>

#if defined(_WIN32)
#undef NO_ERROR
#endif

#if defined(__vxworks) && defined(__arm__) && (__GNUC__ == 2)
#define IS_VXWORKS_ARM  1
#else
#define IS_VXWORKS_ARM  0
#endif

#if SIZE_MAX == 18446744073709551615ull
#define MACHINE_BIT_SIZE 64
#elif SIZE_MAX == 4294967295
#define MACHINE_BIT_SIZE 32
#else
#error "unknown"
#endif

#if MACHINE_BIT_SIZE == 64
#pragma pack(8)
#elif MACHINE_BIT_SIZE == 32
#pragma pack(4)
#else
#error "unknown"
#endif


/* defines */ 

/* system limits */

/*  max number of user partitions, excluding the kernel one */

#define SYSTEM_LIMIT_NUMBER_OF_PARTITIONS     255

#define SYSTEM_LIMIT_NUMBER_OF_MESSAGES       512
#define SYSTEM_LIMIT_MESSAGE_SIZE             0x100000

#define SYSTEM_LIMIT_NUMBER_OF_BUFFERS        512
#define SYSTEM_LIMIT_NUMBER_OF_EVENTS         512
#define SYSTEM_LIMIT_NUMBER_OF_SEMAPHORES     512

/* 
 * NOTE : The following 4 limits are NOT enforced by the OS 
 * These limits are defined for the purpose of compliance 
 * with Arinc Specification 653 Revision 1, but not enforced. 
 * The only limit is that of physical memory available 
 */

#define SYSTEM_LIMIT_NUMBER_OF_BLACKBOARDS    512
#define SYSTEM_LIMIT_NUMBER_OF_PROCESSES      1024

#define SYSTEM_LIMIT_NUMBER_OF_PARTITION_PORTS  1024
#define SYSTEM_LIMIT_NUMBER_OF_SYSTEM_PORTS   10240

/* defines char bit array size for max # of partitions */

#define SYSTEM_PARTS_BIT_ARRAY_SIZE howmany(SYSTEM_LIMIT_NUMBER_OF_PARTITIONS,CHAR_BIT)

/* PORT queuing definition */

#define PORT_Q_OVERFLOW				1
#define PORT_Q_AVAILABLE_AND_OVERFLOW		2
#define PORT_Q_RETRY				3
#define PORT_Q_AVAILABLE			4

#define PORT_Q_NO_DATA_IN_SOURCE		5
#define PORT_Q_DMA_OPTIMIZED			6
#define PORT_Q_DISTRIBUTION			7
#define PORT_Q_SOURCE_NOT_INIT			8
#define PORT_Q_DEST_UNAVAILABLE			9
#define PORT_Q_IMMEDIATE_RETRY 			10

/* PORT sampling definition */

#define PORT_S_RETRY				1
#define PORT_S_DMA_OPTIMIZED			2
#define PORT_S_NO_DATA_IN_SOURCE		3
#define PORT_S_DEST_UNAVAILABLE			4

/* Global type definitions */ 

typedef unsigned char       APEX_BYTE;              /*  8 bits unsigned   */
typedef unsigned short int  APEX_WORD;              /* 16 bits unsigned   */
typedef long int            APEX_INTEGER;           /* 32 bits            */
typedef unsigned long       APEX_UNSIGNED;          /* 32 bits unsigned   */
typedef long long           APEX_LONG_INTEGER;      /* 64 bits            */
typedef unsigned long long  APEX_UNSIGNED_LONG;     /* 64 bits unsigned   */

typedef APEX_INTEGER        PROCESS_ID_TYPE;        /* object ident type  */ 

typedef enum {
    APEX_FALSE = 0,
    APEX_TRUE = 1
} APEX_BOOL;

#define APEX_OK			0
#define APEX_ERROR		-1

typedef enum RETURN_CODE_VALUE_TYPE        /* return code type */ 
    {
    NO_ERROR       = 0, /* request valid and operation performed       */ 
    NO_ACTION      = 1, /* status of system unaffected by request      */ 
    NOT_AVAILABLE  = 2, /* resource required by request is unavailable */ 
    INVALID_PARAM  = 3, /* invalid parameter specified in request      */ 
    INVALID_CONFIG = 4, /* parameter incompatible with configuration   */
    INVALID_MODE   = 5, /* request incompatible with current mode      */ 
    TIMED_OUT      = 6  /* timeout tied-up with request has expired    */
    } RETURN_CODE_TYPE;

#define MAX_NAME_LENGTH                 30    /* name length                */ 

typedef char            NAME_TYPE[MAX_NAME_LENGTH]; 
  
typedef void            (*SYSTEM_ADDRESS_TYPE); /* address type       */ 

typedef APEX_BYTE *     MESSAGE_ADDR_TYPE;  /* message type             */ 

typedef APEX_INTEGER    MESSAGE_SIZE_TYPE;  /* message size type        */ 

typedef APEX_INTEGER    MESSAGE_RANGE_TYPE; /* message number type      */ 

typedef enum PORT_DIRECTION_VALUE_TYPE /* port direction type */ 
    {
    SOURCE = 0, 
    DESTINATION = 1
    } PORT_DIRECTION_TYPE;

typedef enum QUEUING_DISCIPLINE_VALUE_TYPE /* queuing discipline type */ 
    {
    FIFO = 0, 
    PRIORITY = 1
    } QUEUING_DISCIPLINE_TYPE;

typedef APEX_LONG_INTEGER    SYSTEM_TIME_TYPE;   /* system time type         */ 

#define INFINITE_TIME_VALUE  (SYSTEM_TIME_TYPE)(-1)
#define ZERO_TIME_VALUE      (SYSTEM_TIME_TYPE)0

typedef APEX_INTEGER     WAITING_RANGE_TYPE; /* priority type      */

typedef APEX_UNSIGNED    STACK_SIZE_TYPE;    /* stack size type    */ 

typedef APEX_INTEGER     LOCK_LEVEL_TYPE;    /* lock level type    */ 


/****/

/* 
 * XXX jhw
 * The domain name is presently used by the payload loader as the unique 
 * identifier that relates payload map entries with their configuration record.
 * The size of the domain name (NAME_LENGTH) is used by the host build during 
 * payload map generation.
 * See $WIND_BASE/share/src/loader/payloadMap.h macro NAME_LENGTH.
 * The value of these two definitions must be kept the same.
 */
       
#define MAX_SCHEDULES		    16	  /* 16 schedules available     */

#define MAX_TIME_VALUE   (0x7fffffffffffffffll) /* max time value (in n sec)*/ 

typedef enum PORT_MODE_VALUE_TYPE /* port mode type */ 
    {
    QUEUING, 
    SAMPLING
    } PORT_MODE_TYPE;


typedef enum PORT_PROTOCOL_VALUE_TYPE   /* queuing port protocol  */
    {
    SENDER_BLOCK,
    RECEIVER_DISCARD,
    NOT_APPLICABLE
    } PORT_PROTOCOL_TYPE;

/* SAP port address structure */

typedef struct SAP_ADDRESS_TYPE
   {
    APEX_BYTE		AddrLength;	/* (8 bits) structure size */
    APEX_BYTE		AddrType;	/* (8 bits) address type */
    APEX_WORD		UDP_PortNumber;	/* (16 bits) src/dst UDP port number */
    APEX_UNSIGNED	IP_Address;	/* (32 bits) src/dst IP address */
    APEX_BYTE		AddrSpare[8];	/* (8 bits * 8) structure padding */
    } SAP_ADDRESS_TYPE;

#define SAP_ADDRESS_TYPE_SIZE sizeof (SAP_ADDRESS_TYPE)

typedef struct port_msg     /* port message header (sampling & queuing) */
    {
    APEX_UNSIGNED_LONG      timeStampSrc; /* the date of message */
    APEX_UNSIGNED_LONG      timeStampDst; /* the date of message */
    int                     length;       /* the length of the message*/
    APEX_UNSIGNED           crc;          /* optional CRC value */
    APEX_UNSIGNED           reserved;     /* reserved for future use by OS */
    APEX_UNSIGNED           spare;        /* available for user application */
    SAP_ADDRESS_TYPE  *     pSrcHeader;   /* ptr to the sousrce SAP header */
    SAP_ADDRESS_TYPE  *     pDstHeader;   /* ptr to the destination SAP header*/
    APEX_UNSIGNED           msgId;        /* unique incremental msg id */
    char  *                 data;         /* ptr to the data */
    } PORT_MSG;

/* time convertion macros */

#define TA_IS_INFINITE(TIME)            \
        (((APEX_LONG_INTEGER) TIME) < 0)   /* Upper bit == 1 */

#define TA_OUT_OF_RANGE(TIME)           \
        (FALSE)

#define TA_EQ(a,b)                      \
        ((a) == (b))

#define TA_GT(a,b)      \
        ((a) > (b))

#define TA_LT(a,b)      \
        ((a) < (b))
        
#define TA_ISZERO(a)    \
        ((a) == 0ll)

#define TA_SET(a,b)     \
        (a = (APEX_LONG_INTEGER)(b))

#define TA_ADD(a,b)     \
        (a += (APEX_LONG_INTEGER)(b))

#define TA_SUB(a,b)     \
        (a -= (APEX_LONG_INTEGER)(b))

#define TA_NORMALIZE(a) \
        (a = (APEX_LONG_INTEGER)(a))                  /* nothing to do */

#define TA_VALID(a)     \
        (!(((APEX_UNSIGNED_LONG) (a) >> 63) & 0x1))   /* Upper bit != 1 */

#define TA_ZERO(a)      \
        (a = 0ll)

/*
 * The math is done as follows : ticks/rate = time/sec 
 * where time is added 'res -1' so that we round up the value
 * this gives : ticks = rate * (time + res -1) / BILLION 
 * since        res = BILLION / rate 
 *              ticks = rate * (time + (BILLION/rate) - 1) / BILLION 
 *              ticks = (rate * time + BILLION - rate) / BILLION 
 *
 * Each macro has its own specific twist (32bit, 64bits, round_up,...
 */ 

#define TA_CONVERT_TO_TICK_EXACT(a,b)     /* 64 bit rounded up */       \
        do {                                                            \
        register INT64 hz = (INT64) sysClkRateGet();                    \
        (a) =  (((INT64) (b) * hz) + 1000000000ll - hz) / 1000000000ll; \
        } while (0)

#define TA_CONVERT_TO_TICK(a,b)           /* 32 bits rounded up */      \
        do {                                                            \
        register INT64 hz = (INT64) sysClkRateGet();                    \
        (a) =  (int) ((((INT64) (b) * hz) + 1000000000ll - hz) / 1000000000ll); \
        } while (0)

#define TA_CONVERT_TO_TICK_UP(a,b)        /* 64 bits rounded up +1 */   \
        do {                                                            \
        register INT64 hz = (INT64) sysClkRateGet();                    \
        if (TA_ISZERO(b))                                               \
            TA_ZERO(a);                                                 \
        else {                                                          \
            (a) =  (((INT64) (b) * hz) + 1000000000ll - hz) / 1000000000ll; \
            (a) += 1;                                                   \
            }                                                           \
        } while (0)

#define TA_CONVERT_FROM_TICK(a,b)                        \
        do {   /* b(ticks) -> a(nsec) */                 \
        register INT64 hz = (INT64) sysClkRateGet();     \
        (a) = (INT64) (b) * 1000000000ll / hz;           \
        } while (0)

#define TA_CONVERT_FROM_TV(a,b)                          \
        {   /* b(timeSpec) -> a(nsec) */                 \
        (a) = (INT64) (b.tv_sec) * 1000000000ull;        \
        (a) += (INT64) (b.tv_nsec);                      \
        }

#define TA_CONVERT_TO_TV(a,b)                            \
        {   /* b(nsec) -> a(timeSpec) */                 \
        (a.tv_sec)  = (long) ((b) / 1000000000ull);      \
        (a.tv_nsec) = (b) - ((a.tv_sec) * 1000000000ull);\
        }

#define TA_SEC(a)                                        \
        ((a) / 1000000000)
#define TA_NSEC(a)                                       \
        ((a) % 1000000000)

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

#ifdef __cplusplus
}
#endif

#endif        /* __INCapexTypeh */

