/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexBuffer.h
**
** 描述:    声明了OSAC缓冲区管理的类型与接口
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
#ifndef __INCapexBufferh
#define __INCapexBufferh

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

/* BUFFER constant definitions */ 

#define MAX_NUMBER_OF_BUFFERS    SYSTEM_LIMIT_NUMBER_OF_BUFFERS

/* BUFFER type definitions */ 

typedef NAME_TYPE      BUFFER_NAME_TYPE;  /* buffer name   */ 
typedef APEX_INTEGER   BUFFER_ID_TYPE;    /*  buffer ident type         */ 

typedef struct                                    /* BUFFER_STATUS_TYPE */
    {
    MESSAGE_RANGE_TYPE NB_MESSAGE;        /* current number of messages */
    MESSAGE_RANGE_TYPE MAX_NB_MESSAGE;    /* maximum number of messages */
    MESSAGE_SIZE_TYPE  MAX_MESSAGE_SIZE;  /* maximum size of message    */
    WAITING_RANGE_TYPE WAITING_PROCESSES; /* number of waitin process   */

    } BUFFER_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

/* BUFFER MANAGEMENT SERVICES */ 

extern void CREATE_BUFFER (BUFFER_NAME_TYPE           BUFFER_NAME,
                           MESSAGE_SIZE_TYPE          MAX_MESSAGE_SIZE,
                           MESSAGE_RANGE_TYPE         MAX_NB_MESSAGE,
                           QUEUING_DISCIPLINE_TYPE    QUEUING_DISCIPLINE,
                           BUFFER_ID_TYPE           * BUFFER_ID,
                           RETURN_CODE_TYPE         * RETURN_CODE);

extern void SEND_BUFFER (BUFFER_ID_TYPE               BUFFER_ID, 
                         MESSAGE_ADDR_TYPE            MESSAGE_ADDR,
                         MESSAGE_SIZE_TYPE            LENGTH, 
                         SYSTEM_TIME_TYPE             TIME_OUT, 
                         RETURN_CODE_TYPE           * RETURN_CODE);

extern void RECEIVE_BUFFER (BUFFER_ID_TYPE            BUFFER_ID, 
                            SYSTEM_TIME_TYPE          TIME_OUT, 
                            MESSAGE_ADDR_TYPE         MESSAGE_ADDR, 
                            MESSAGE_SIZE_TYPE       * LENGTH, 
                            RETURN_CODE_TYPE        * RETURN_CODE);

extern void GET_BUFFER_ID (BUFFER_NAME_TYPE           BUFFER_NAME, 
                           BUFFER_ID_TYPE           * BUFFER_ID, 
                           RETURN_CODE_TYPE         * RETURN_CODE);

extern void GET_BUFFER_STATUS (BUFFER_ID_TYPE         BUFFER_ID, 
                               BUFFER_STATUS_TYPE   * BUFFER_STATUS, 
                               RETURN_CODE_TYPE     * RETURN_CODE);

#else        /* __STDC__ */

/* BUFFER MANAGEMENT SERVICES */ 

extern void CREATE_BUFFER ();
extern void SEND_BUFFER ();
extern void RECEIVE_BUFFER ();
extern void GET_BUFFER_ID ();
extern void GET_BUFFER_STATUS ();

#endif        /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif /* __INCapexBufferh */
