/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexProcess.h
**
** 描述:    声明了OSAC进程管理的类型与接口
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
#ifndef __INCapexProcessh
#define __INCapexProcessh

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

#define MAX_NUMBER_OF_PROCESSES SYSTEM_LIMIT_NUMBER_OF_PROCESSES  

#define MAX_PRIORITY_VALUE       249    /* max priority value (0 is lowest) */

#define MIN_PRIORITY_VALUE         0    /* min priority value (0 is lowest) */

#define MAX_LOCK_LEVEL            32    /* max lock level                   */ 

#define MAX_STACK_SIZE      0x800000         /* max stack size, 8MB */

#define PROCESS_NOT_PERIODIC       0         /* process is not periodic */

/* PROCESS types definitions  */

typedef NAME_TYPE        PROCESS_NAME_TYPE;  /* process name type  */

typedef APEX_INTEGER     PRIORITY_TYPE;      /* priority type      */

typedef enum PROCESS_STATE_VALUE_TYPE        /* process state type */
   {
   DORMANT = 0,
   READY   = 1,
   RUNNING = 2,
   WAITING = 3
   } PROCESS_STATE_TYPE;

typedef enum DEADLINE_VALUE_TYPE             /* deadline response type   */
    {
    SOFT   = 0,
    HARD   = 1 
    } DEADLINE_TYPE;


typedef struct                                  /* process attribute type    */
    {
    PROCESS_NAME_TYPE     NAME;                 /* process name              */
    SYSTEM_ADDRESS_TYPE   ENTRY_POINT;          /* starting address          */
    STACK_SIZE_TYPE       STACK_SIZE;           /* stack size                */
    PRIORITY_TYPE         BASE_PRIORITY;        /* process base priority     */
    SYSTEM_TIME_TYPE      PERIOD;               /* process period            */
    SYSTEM_TIME_TYPE      TIME_CAPACITY;        /* time capacity             */
    DEADLINE_TYPE         DEADLINE;             /* deadline type (soft/hard) */
    } PROCESS_ATTRIBUTE_TYPE;

typedef struct                                  /* process status type      */
    {
    PROCESS_ATTRIBUTE_TYPE ATTRIBUTES;          /* process attributes       */
    PRIORITY_TYPE          CURRENT_PRIORITY;    /* process current priority */
    SYSTEM_TIME_TYPE       DEADLINE_TIME;       /* time to next deadline    */
    PROCESS_STATE_TYPE     PROCESS_STATE;       /* process state            */
    } PROCESS_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void GET_PROCESS_ID (PROCESS_NAME_TYPE PROCESS_NAME,
			   PROCESS_ID_TYPE * PROCESS_ID,
			   RETURN_CODE_TYPE * RETURN_CODE);
extern void GET_MY_ID (PROCESS_ID_TYPE * PROCESS_ID,
		       RETURN_CODE_TYPE * RETURN_CODE);
extern void GET_PROCESS_STATUS (PROCESS_ID_TYPE PROCESS_ID,
				PROCESS_STATUS_TYPE * PROCESS_STATUS,
				RETURN_CODE_TYPE * RETURN_CODE);
extern void CREATE_PROCESS (PROCESS_ATTRIBUTE_TYPE * ATTRIBUTES,
			    PROCESS_ID_TYPE * PROCESS_ID,
			    RETURN_CODE_TYPE * RETURN_CODE);
extern void SET_PRIORITY (PROCESS_ID_TYPE PROCESS_ID,
			  PRIORITY_TYPE PRIORITY,
			  RETURN_CODE_TYPE * RETURN_CODE);
extern void SUSPEND_SELF (SYSTEM_TIME_TYPE TIME_OUT,
			 RETURN_CODE_TYPE * RETURN_CODE);
extern void SUSPEND (PROCESS_ID_TYPE PROCESS_ID,
		     RETURN_CODE_TYPE * RETURN_CODE);
extern void RESUME (PROCESS_ID_TYPE PROCESS_ID,
		    RETURN_CODE_TYPE * RETURN_CODE);
extern void STOP_SELF  (void);
extern void STOP (PROCESS_ID_TYPE PROCESS_ID,
		  RETURN_CODE_TYPE * RETURN_CODE);
extern void START (PROCESS_ID_TYPE PROCESS_ID,
		   RETURN_CODE_TYPE * RETURN_CODE);
extern void DELAYED_START (PROCESS_ID_TYPE PROCESS_ID,
		           SYSTEM_TIME_TYPE  DELAY_TIME,
		           RETURN_CODE_TYPE * RETURN_CODE);
extern void LOCK_PREEMPTION (LOCK_LEVEL_TYPE * LOCK_LEVEL,
			     RETURN_CODE_TYPE * RETURN_CODE);
extern void UNLOCK_PREEMPTION (LOCK_LEVEL_TYPE * LOCK_LEVEL,
			       RETURN_CODE_TYPE * RETURN_CODE);
extern void apexTimeMonitorProcGet (PROCESS_ID_TYPE PROCESS_ID,
                                    SYSTEM_TIME_TYPE * procTime,
                                    SYSTEM_TIME_TYPE *  refTime,
                                    SYSTEM_TIME_TYPE *  DLMinTime,
                                    SYSTEM_TIME_TYPE *  DLMaxTime,
                                    RETURN_CODE_TYPE *  RETURN_CODE);
extern PROCESS_ID_TYPE procIdFromTaskIdGet (int taskId);
extern int taskIdFromProcIdGet (PROCESS_ID_TYPE procId);
extern int apex_lib_init(char *part_name);

#else   /* __STDC__ */

extern void GET_PROCESS_ID ();
extern void GET_MY_ID ();
extern void GET_PROCESS_STATUS ();
extern void CREATE_PROCESS ();
extern void SET_PRIORITY ();
extern void SUSPEND_SELF ();
extern void SUSPEND ();
extern void RESUME ();
extern void STOP_SELF ();
extern void STOP ();
extern void START ();
extern void DELAYED_START ();
extern void LOCK_PREEMPTION ();
extern void UNLOCK_PREEMPTION ();
extern void apexTimeMonitorProcGet ();
extern PROCESS_ID_TYPE procIdFromTaskIdGet ();
extern int taskIdFromProcIdGet ();

#endif  /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif /* __INCapexProcessh */

