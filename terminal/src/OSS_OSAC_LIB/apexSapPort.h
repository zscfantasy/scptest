/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexSapPort.h
**
** 描述:    声明了OSAC服务访问点端口管理的类型与接口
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
#ifndef __INCapexSapPorth
#define __INCapexSapPorth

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

#define SAP_ADDR_TYPE_UNKNOWN 0                   /* unknown address type */ 
#define SAP_ADDR_TYPE_INET    1                   /* address type is IP address type */
#define SAP_ADDR_TYPE_AFDX    SAP_ADDR_TYPE_INET  /* AFDX address type, alias for IP type */
#define SAP_ADDR_TYPE_LAST    SAP_ADDR_TYPE_AFDX  /* last valid SAP address type */

#define SAP_ADDRESS_TYPE_MAX_SIZE 255

/* SAP PORT type definitions */

typedef APEX_INTEGER   SAP_PORT_ID_TYPE;      /* SAP port ident type */
typedef NAME_TYPE      SAP_PORT_NAME_TYPE;    /* SAP port name type */

/* structure returned by SAP port status query */

typedef struct                               /* SAP port status type */
    {
    MESSAGE_RANGE_TYPE     NB_MESSAGE;        /* number of messages */
    MESSAGE_RANGE_TYPE     MAX_NB_MESSAGE;    /* maximum number of messages */ 
    MESSAGE_SIZE_TYPE      MAX_MESSAGE_SIZE;  /* max message size */ 
    PORT_DIRECTION_TYPE    PORT_DIRECTION;    /* port direction */
    WAITING_RANGE_TYPE     WAITING_PROCESSES; /* max number of processes */
    SAP_ADDRESS_TYPE       CURRENT_DEST_ADDR; /* Current SAP destination addr */
    SAP_ADDRESS_TYPE       CURRENT_SRC_ADDR;  /* Current SAP source address */
    } SAP_PORT_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void CREATE_SAP_PORT (SAP_PORT_NAME_TYPE      SAP_PORT_NAME,
                             MESSAGE_SIZE_TYPE       MAX_MESSAGE_SIZE, 
                             MESSAGE_RANGE_TYPE      MAX_NB_MESSAGE,
                             PORT_DIRECTION_TYPE     PORT_DIRECTION,
                             QUEUING_DISCIPLINE_TYPE QUEUING_DISCIPLINE,
                             SAP_PORT_ID_TYPE *      SAP_PORT_ID,
                             RETURN_CODE_TYPE *      RETURN_CODE);

extern void SEND_SAP_MESSAGE  (SAP_PORT_ID_TYPE   SAP_PORT_ID,
			       MESSAGE_ADDR_TYPE  MESSAGE_ADDR,
			       MESSAGE_SIZE_TYPE  LENGTH,
			       SYSTEM_TIME_TYPE   TIME_OUT,
			       SAP_ADDRESS_TYPE * DESTINATION_ADDR,
			       RETURN_CODE_TYPE * RETURN_CODE);

extern void RECEIVE_SAP_MESSAGE  (SAP_PORT_ID_TYPE    SAP_PORT_ID,
				  SYSTEM_TIME_TYPE    TIME_OUT,
				  MESSAGE_ADDR_TYPE   MESSAGE_ADDR,
				  MESSAGE_SIZE_TYPE * LENGTH,
				  SAP_ADDRESS_TYPE *  SOURCE_ADDR, 
				  RETURN_CODE_TYPE *  RETURN_CODE );

extern void GET_SAP_PORT_ID (SAP_PORT_NAME_TYPE SAP_PORT_NAME,
                             SAP_PORT_ID_TYPE * SAP_PORT_ID,
                             RETURN_CODE_TYPE * RETURN_CODE);

extern void GET_SAP_PORT_STATUS (SAP_PORT_ID_TYPE       SAP_PORT_ID,
                                 SAP_PORT_STATUS_TYPE * SAP_PORT_STATUS,
                                 RETURN_CODE_TYPE *     RETURN_CODE );

#else   /* __STDC__ */

extern void CREATE_SAP_PORT ( );
extern void SEND_SAP_MESSAGE ( );
extern void RECEIVE_SAP_MESSAGE ( );
extern void GET_SAP_PORT_ID ( );
extern void GET_SAP_PORT_STATUS ( );

#endif  /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif /* __INC_apexSapPort_H */

