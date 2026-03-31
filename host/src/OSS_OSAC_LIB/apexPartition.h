/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexPartition.h
**
** 描述:    声明了OSAC分区管理的类型与接口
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
#ifndef __INCapexPartitionh
#define __INCapexPartitionh

#ifdef __cplusplus
extern "C" {
#endif

#include "apexType.h"

#if MACHINE_BIT_SIZE == 64
#pragma pack(8)
#elif MACHINE_BIT_SIZE == 32
#pragma pack(4)
#else
#error "unknown"
#endif

/* defines */

/* should be no more than SYSTEM_LIMIT_NUMBER_OF_PARTITIONS */

#define MAX_NUMBER_OF_PARTITIONS SYSTEM_LIMIT_NUMBER_OF_PARTITIONS

#define TRANSITION_MAJOR 0x00 /* transition after major frame    */
#define TRANSITION_MINOR 0x01 /* transition after current window */
#define TRANSITION_TICK  0x02 /* transition at the next tick     */

/* The following lines are used only by vThreads */

#ifndef AE653_BUILD

/* typedefs */

typedef APEX_INTEGER PARTITION_ID_TYPE; /* partition ident types */

typedef enum OPERATING_MODE_VALUE_TYPE  /* operating mode type */
    {
    IDLE       = 0, /* the partition is not active */
    COLD_START = 1, /* the partition starts its initialization */
    WARM_START = 2, /* the partition starts its initialization */
    NORMAL     = 3  /* end of initialization, and starts running */
    } OPERATING_MODE_TYPE;

typedef enum START_CONDITION_VALUE_TYPE      /* mode reason type */
    {
    NORMAL_START         = 0, /* normal power-up */
    PARTITION_RESTART    = 1, /* due to COLD_START or WARM_START       */
    HM_MODULE_RESTART    = 2, /* recovery action taken at module level */
    HM_PARTITION_RESTART = 3, /* recovery action taken at partition level */
    POWER_ERROR_RESTART  = 4  /* WRS extension to ARINC-653            */
    } START_CONDITION_TYPE;

typedef struct                           /* partition status type */
    {
    PARTITION_ID_TYPE    IDENTIFIER;     /* partition identifier */
    SYSTEM_TIME_TYPE     PERIOD;         /* partition period */
    SYSTEM_TIME_TYPE     DURATION;       /* partition duration */
    LOCK_LEVEL_TYPE      LOCK_LEVEL;     /* the partition lock level */
    OPERATING_MODE_TYPE  OPERATING_MODE; /* operation mode : idle, normal... */
    START_CONDITION_TYPE START_CONDITION;/* the cause of entering the 
                                          * COLD_START or WARM_START mode 
                                          */
    } PARTITION_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void GET_PARTITION_STATUS (PARTITION_STATUS_TYPE * PARTITION_STATUS,
				  RETURN_CODE_TYPE * RETURN_CODE );
extern void SET_PARTITION_MODE (OPERATING_MODE_TYPE OPERATING_MODE,
				RETURN_CODE_TYPE * RETURN_CODE );
extern void SET_SCHEDULE_MODE (APEX_UNSIGNED SCHEDULE_INDEX,
                               APEX_UNSIGNED SCHEDULE_MODE,
                               RETURN_CODE_TYPE * RETURN_CODE );

#else   /* __STDC__ */

extern void GET_PARTITION_STATUS ();
extern void SET_PARTITION_MODE ();
extern void SET_SCHEDULE_MODE ();

#endif  /* __STDC__ */

#endif /* AE653_BUILD */

#ifdef __cplusplus
}
#endif

#endif /* __INCapexPartitionh */
