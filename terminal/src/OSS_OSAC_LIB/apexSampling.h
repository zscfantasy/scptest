/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexSampling.h
**
** 描述:    声明了OSAC采样端口管理的类型与接口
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
#ifndef __INCapexSamplingh
#define __INCapexSamplingh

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

#if defined(_WIN32)
#undef VALID
#undef INVALID
#endif

/* SAMPLING PORT constant definitions */ 

/* These values limit the range of corresponding configuration parameters */

#define MAX_NUMBER_OF_SAMPLING_PORTS SYSTEM_LIMIT_NUMBER_OF_SAMPLING_PORTS

/* SAMPLING PORT type definitions */ 

typedef NAME_TYPE SAMPLING_PORT_NAME_TYPE; /* port name type */ 

typedef APEX_INTEGER SAMPLING_PORT_ID_TYPE; /* sampling port ident type */ 

typedef enum VALIDITY_VALUE_TYPE
    {
    INVALID = 0,
    VALID   = 1
    } VALIDITY_TYPE;

typedef struct /* sampling port status type */ 
    {
    MESSAGE_SIZE_TYPE       MAX_MESSAGE_SIZE;   /* port size */
    PORT_DIRECTION_TYPE     PORT_DIRECTION;     /* port direction */
    SYSTEM_TIME_TYPE        REFRESH_PERIOD;     /* refresh period */
    VALIDITY_TYPE           LAST_MSG_VALIDITY;  /* message validity */
    } SAMPLING_PORT_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void CREATE_SAMPLING_PORT (SAMPLING_PORT_NAME_TYPE   SAMPLING_PORT_NAME, 
                                  MESSAGE_SIZE_TYPE         MAX_MESSAGE_SIZE, 
				  PORT_DIRECTION_TYPE       PORT_DIRECTION, 
				  SYSTEM_TIME_TYPE          REFRESH_PERIOD, 
				  SAMPLING_PORT_ID_TYPE   * SAMPLING_PORT_ID, 
				  RETURN_CODE_TYPE        * RETURN_CODE);

extern void WRITE_SAMPLING_MESSAGE (SAMPLING_PORT_ID_TYPE   SAMPLING_PORT_ID, 
				    MESSAGE_ADDR_TYPE       MESSAGE_ADDR,
				    MESSAGE_SIZE_TYPE       LENGTH, 
				    RETURN_CODE_TYPE      * RETURN_CODE);

extern void READ_SAMPLING_MESSAGE (SAMPLING_PORT_ID_TYPE    SAMPLING_PORT_ID, 
				   MESSAGE_ADDR_TYPE        MESSAGE_ADDR, 
				   MESSAGE_SIZE_TYPE      * LENGTH, 
                                   VALIDITY_TYPE          * VALIDITY, 
				   RETURN_CODE_TYPE       * RETURN_CODE);

extern void GET_SAMPLING_PORT_ID (SAMPLING_PORT_NAME_TYPE   SAMPLING_PORT_NAME,
				  SAMPLING_PORT_ID_TYPE   * SAMPLING_PORT_ID, 
				  RETURN_CODE_TYPE        * RETURN_CODE);

extern void GET_SAMPLING_PORT_STATUS (SAMPLING_PORT_ID_TYPE SAMPLING_PORT_ID, 
				      SAMPLING_PORT_STATUS_TYPE * SAMPLING_PORT_STATUS, 
				      RETURN_CODE_TYPE    * RETURN_CODE);
#else   /* __STDC__ */

extern void CREATE_SAMPLING_PORT ( );
extern void WRITE_SAMPLING_MESSAGE ( );
extern void READ_SAMPLING_MESSAGE ( );
extern void GET_SAMPLING_PORT_ID ( );
extern void GET_SAMPLING_PORT_STATUS ( );

#endif  /* __STDC__ */


#ifdef __cplusplus
}
#endif

#endif /* __INCapexSamplingh */

