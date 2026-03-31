/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexSemaphore.h
**
** 描述:    声明了OSAC信号量的类型与接口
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
#ifndef __INCapexSemaphoreh
#define __INCapexSemaphoreh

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

/* SEMAPHORE constant definitions */ 

#define MAX_NUMBER_OF_SEMAPHORES   SYSTEM_LIMIT_NUMBER_OF_SEMAPHORES

#define MAX_SEMAPHORE_VALUE      32767         /* max semaphore value */ 

/* SEMAPHORE type definitions */ 

typedef char          SEMAPHORE_NAME_TYPE[MAX_NAME_LENGTH]; /* semaphore name  */ 

typedef APEX_INTEGER  SEMAPHORE_ID_TYPE;      /* semaphore ident type */ 

typedef APEX_INTEGER  SEMAPHORE_VALUE_TYPE;   /* semaphore value type */ 

typedef struct                                 /* SEMAPHORE_STATUS_TYPE */
    {
    SEMAPHORE_VALUE_TYPE CURRENT_VALUE;        /* current value of counter  */
    SEMAPHORE_VALUE_TYPE MAXIMUM_VALUE;        /* maximumvalue of counter   */
    WAITING_RANGE_TYPE   WAITING_PROCESSES;    /* number of waiting process */
    } SEMAPHORE_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

/* SEMAPHORE MANAGEMENT SERVICES */ 

extern void CREATE_SEMAPHORE (SEMAPHORE_NAME_TYPE         SEMAPHORE_NAME, 
                              SEMAPHORE_VALUE_TYPE        CURRENT_VALUE, 
                              SEMAPHORE_VALUE_TYPE        MAXIMUM_VALUE, 
                              QUEUING_DISCIPLINE_TYPE     QUEUING_DISCIPLINE, 
                              SEMAPHORE_ID_TYPE         * SEMAPHORE_ID, 
                              RETURN_CODE_TYPE          * RETURN_CODE);

extern void WAIT_SEMAPHORE (SEMAPHORE_ID_TYPE             SEMAPHORE_ID, 
                            SYSTEM_TIME_TYPE              TIME_OUT, 
                            RETURN_CODE_TYPE            * RETURN_CODE);

extern void SIGNAL_SEMAPHORE (SEMAPHORE_ID_TYPE           SEMAPHORE_ID, 
                              RETURN_CODE_TYPE          * RETURN_CODE);

extern void GET_SEMAPHORE_ID (SEMAPHORE_NAME_TYPE         SEMAPHORE_NAME, 
                              SEMAPHORE_ID_TYPE         * SEMAPHORE_ID, 
                              RETURN_CODE_TYPE          * RETURN_CODE);

extern void GET_SEMAPHORE_STATUS (SEMAPHORE_ID_TYPE       SEMAPHORE_ID, 
                                  SEMAPHORE_STATUS_TYPE * SEMAPHORE_STATUS, 
                                  RETURN_CODE_TYPE      * RETURN_CODE);

#else        /* __STDC__ */

/* SEMAPHORE MANAGEMENT SERVICES */ 

extern void CREATE_SEMAPHORE ();
extern void WAIT_SEMAPHORE ();
extern void SIGNAL_SEMAPHORE ();
extern void GET_SEMAPHORE_ID ();
extern void GET_SEMAPHORE_STATUS ();

#endif        /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif /* __INCapexSemaphoreh */
