/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexBlackboard.h
**
** 描述:    声明了OSAC黑板管理的类型与接口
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
#ifndef __INCapexBlackboardh
#define __INCapexBlackboardh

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

#define MAX_NUMBER_OF_BLACKBOARDS    SYSTEM_LIMIT_NUMBER_OF_BLACKBOARDS

/* blackboard typedefs */

typedef APEX_INTEGER BLACKBOARD_ID_TYPE;       /* blackboard ID type */
typedef NAME_TYPE    BLACKBOARD_NAME_TYPE;     /* name type */

typedef enum
    {
    EMPTY    = 0,
    OCCUPIED = 1
    } EMPTY_INDICATOR_TYPE;             /* blackboard empty indicator type */

typedef struct
    {
    EMPTY_INDICATOR_TYPE EMPTY_INDICATOR;     /* blackboard empty indicator */
    MESSAGE_SIZE_TYPE    MAX_MESSAGE_SIZE;    /* blackboard message size */
    WAITING_RANGE_TYPE   WAITING_PROCESSES;   /* nb of waiting processes */
    } BLACKBOARD_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void CREATE_BLACKBOARD (BLACKBOARD_NAME_TYPE  BLACKBOARD_NAME, 
                               MESSAGE_SIZE_TYPE     MAX_MESSAGE_SIZE, 
                               BLACKBOARD_ID_TYPE  * BLACKBOARD_ID, 
                               RETURN_CODE_TYPE    * RETURN_CODE);

extern void DISPLAY_BLACKBOARD (BLACKBOARD_ID_TYPE  BLACKBOARD_ID, 
                                MESSAGE_ADDR_TYPE   MESSAGE_ADDR,
                                MESSAGE_SIZE_TYPE   LENGTH, 
                                RETURN_CODE_TYPE  * RETURN_CODE);

extern void READ_BLACKBOARD (BLACKBOARD_ID_TYPE   BLACKBOARD_ID, 
                             SYSTEM_TIME_TYPE     TIME_OUT, 
                             MESSAGE_ADDR_TYPE    MESSAGE_ADDR, 
                             MESSAGE_SIZE_TYPE  * LENGTH, 
                             RETURN_CODE_TYPE   * RETURN_CODE);

extern void CLEAR_BLACKBOARD (BLACKBOARD_ID_TYPE   BLACKBOARD_ID,
                              RETURN_CODE_TYPE   * RETURN_CODE);

extern void GET_BLACKBOARD_ID (BLACKBOARD_NAME_TYPE   BLACKBOARD_NAME,
                               BLACKBOARD_ID_TYPE   * BLACKBOARD_ID,
                               RETURN_CODE_TYPE     * RETURN_CODE);

extern void GET_BLACKBOARD_STATUS (BLACKBOARD_ID_TYPE       BLACKBOARD_ID,
                                   BLACKBOARD_STATUS_TYPE * BLACKBOARD_STATUS,
                                   RETURN_CODE_TYPE       * RETURN_CODE);

#else   /* __STDC__ */

extern void CREATE_BLACKBOARD ();
extern void DISPLAY_BLACKBOARD ();
extern void READ_BLACKBOARD ();
extern void CLEAR_BLACKBOARD ();
extern void GET_BLACKBOARD_ID ();
extern void GET_BLACKBOARD_STATUS ();

#endif  /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif  /* __INCapexBlackboardh */
