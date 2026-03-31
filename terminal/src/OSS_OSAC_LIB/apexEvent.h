/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexEvent.h
**
** 描述:    声明了OSAC事件的类型与接口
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
#ifndef __INCapexEventh
#define __INCapexEventh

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

/* event constants definitions */ 

#define MAX_NUMBER_OF_EVENTS     SYSTEM_LIMIT_NUMBER_OF_EVENTS

/* event typedefs */

typedef NAME_TYPE    EVENT_NAME_TYPE;  /* event name type */

typedef APEX_INTEGER EVENT_ID_TYPE;     /* event ID type */

typedef enum EVENT_STATE_VALUE_TYPE
    {
    DOWN = 0,
    UP   = 1
    } EVENT_STATE_TYPE;                 /* event state type */


typedef struct
    {
    EVENT_STATE_TYPE EVENT_STATE;               /* event state */
    WAITING_RANGE_TYPE WAITING_PROCESSES;       /* nb of waiting processes */
    } EVENT_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void CREATE_EVENT (EVENT_NAME_TYPE    EVENT_NAME, 
                          EVENT_ID_TYPE    * EVENT_ID, 
                          RETURN_CODE_TYPE * RETURN_CODE);

extern void SET_EVENT (EVENT_ID_TYPE         EVENT_ID, 
                       RETURN_CODE_TYPE    * RETURN_CODE);

extern void RESET_EVENT (EVENT_ID_TYPE       EVENT_ID, 
                         RETURN_CODE_TYPE  * RETURN_CODE);

extern void WAIT_EVENT (EVENT_ID_TYPE        EVENT_ID, 
                        SYSTEM_TIME_TYPE     TIME_OUT, 
                        RETURN_CODE_TYPE   * RETURN_CODE);

extern void GET_EVENT_ID (EVENT_NAME_TYPE    EVENT_NAME, 
                          EVENT_ID_TYPE    * EVENT_ID, 
                          RETURN_CODE_TYPE * RETURN_CODE);

extern void GET_EVENT_STATUS (EVENT_ID_TYPE       EVENT_ID, 
                              EVENT_STATUS_TYPE * EVENT_STATUS, 
                              RETURN_CODE_TYPE  * RETURN_CODE);

#else   /* __STDC__ */

extern void CREATE_EVENT ();
extern void SET_EVENT ();
extern void RESET_EVENT ();
extern void WAIT_EVENT ();
extern void GET_EVENT_ID ();
extern void GET_EVENT_STATUS ();

#endif  /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif  /* __INCapexEventh */
