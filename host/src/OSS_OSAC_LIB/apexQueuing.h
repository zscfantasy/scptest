/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexQueuing.h
**
** 描述:    声明了OSAC队列端口管理的类型与接口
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
#ifndef __INCapexQueuingh
#define __INCapexQueuingh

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

/* QUEUING PORT constant definitions */

#define MAX_NUMBER_OF_QUEUING_PORTS SYSTEM_LIMIT_NUMBER_OF_QUEUING_PORTS

/* QUEUING PORT type definitions */

typedef APEX_INTEGER QUEUING_PORT_ID_TYPE;   /* queuing port ident type */
typedef NAME_TYPE    QUEUING_PORT_NAME_TYPE;  /* name type */

typedef struct                               /* queuing port status type */
    {
    MESSAGE_RANGE_TYPE     NB_MESSAGE;        /* number of messages */
    MESSAGE_RANGE_TYPE     MAX_NB_MESSAGE;    /* maximum number of messages */ 
    MESSAGE_SIZE_TYPE      MAX_MESSAGE_SIZE;  /* max message size */ 
    PORT_DIRECTION_TYPE    PORT_DIRECTION;    /* port direction */
    WAITING_RANGE_TYPE     WAITING_PROCESSES; /* max number of processes */
    } QUEUING_PORT_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void CREATE_QUEUING_PORT (QUEUING_PORT_NAME_TYPE  QUEUING_PORT_NAME,
				 MESSAGE_SIZE_TYPE       MAX_MESSAGE_SIZE, 
				 MESSAGE_RANGE_TYPE      MAX_NB_MESSAGE,
				 PORT_DIRECTION_TYPE     PORT_DIRECTION,
				 QUEUING_DISCIPLINE_TYPE QUEUING_DISCIPLINE,
				 QUEUING_PORT_ID_TYPE  * QUEUING_PORT_ID,
				 RETURN_CODE_TYPE      * RETURN_CODE);

extern void SEND_QUEUING_MESSAGE (QUEUING_PORT_ID_TYPE   QUEUING_PORT_ID,
				  MESSAGE_ADDR_TYPE      MESSAGE_ADDR,
				  MESSAGE_SIZE_TYPE      LENGTH,
				  SYSTEM_TIME_TYPE       TIME_OUT,
				  RETURN_CODE_TYPE     * RETURN_CODE);

extern void RECEIVE_QUEUING_MESSAGE (QUEUING_PORT_ID_TYPE QUEUING_PORT_ID,
				     SYSTEM_TIME_TYPE     TIME_OUT,
				     MESSAGE_ADDR_TYPE    MESSAGE_ADDR,
				     MESSAGE_SIZE_TYPE  * LENGTH,
				     RETURN_CODE_TYPE   * RETURN_CODE);

extern void GET_QUEUING_PORT_ID (QUEUING_PORT_NAME_TYPE   QUEUING_PORT_NAME,
				 QUEUING_PORT_ID_TYPE   * QUEUING_PORT_ID,
				 RETURN_CODE_TYPE       * RETURN_CODE);

extern void GET_QUEUING_PORT_STATUS (QUEUING_PORT_ID_TYPE       QUEUING_PORT_ID,
				     QUEUING_PORT_STATUS_TYPE * QUEUING_PORT_STATUS,
				     RETURN_CODE_TYPE         * RETURN_CODE);

#else   /* __STDC__ */

extern void CREATE_QUEUING_PORT ( );
extern void SEND_QUEUING_MESSAGE ( );
extern void RECEIVE_QUEUING_MESSAGE ();
extern void GET_QUEUING_PORT_ID ();
extern void GET_QUEUING_PORT_STATUS ();

#endif  /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif /* __INCapexQueuingh */

