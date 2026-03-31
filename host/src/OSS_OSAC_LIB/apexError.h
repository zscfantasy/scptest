/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexError.h
**
** 描述:    声明了OSAC监控监控管理的类型与接口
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
#ifndef __INCapexErrorh
#define __INCapexErrorh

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

/* #include "hmTypes.h" */
#define HM_MAX_SIZE_EVENT_MSG   256

/* defines */ 

#define MAX_ERROR_MESSAGE_SIZE  64

#if (MAX_ERROR_MESSAGE_SIZE > HM_MAX_SIZE_EVENT_MSG)
    #error "MAX_ERROR_MESSAGE_SIZE must be less than HM_MAX_SIZE_EVENT_MSG"
#endif

/* typedefs */ 

/* error message type */

typedef APEX_INTEGER    ERROR_MESSAGE_SIZE_TYPE;  /* error message size type */

typedef APEX_BYTE       ERROR_MESSAGE_TYPE[MAX_ERROR_MESSAGE_SIZE]; 


typedef enum ERROR_CODE_VALUE_TYPE /* error types */ 
    {
    DEADLINE_MISSED = 0,        /* deadline missed */
    APPLICATION_ERROR,          /* application error */
    NUMERIC_ERROR,              /* numeric error */
    ILLEGAL_REQUEST,            /* invalid or illegal OS call */
    STACK_OVERFLOW,             /* process stack overflow */
    MEMORY_VIOLATION,           /* Memory violation */
    HARDWARE_FAULT,             /* hardware fault */
    POWER_FAIL                  /* power failure indication */
    } ERROR_CODE_TYPE;

typedef struct             /* error status type */ 
    {
    ERROR_CODE_TYPE         ERROR_CODE;
    ERROR_MESSAGE_TYPE      MESSAGE;
    ERROR_MESSAGE_SIZE_TYPE LENGTH;
    PROCESS_ID_TYPE         FAILED_PROCESS_ID;
    SYSTEM_ADDRESS_TYPE     FAILED_ADDRESS;
    } ERROR_STATUS_TYPE;

#if IS_VXWORKS_ARM
#pragma pack(0)
#else
#pragma pack()
#endif

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void REPORT_APPLICATION_MESSAGE (MESSAGE_ADDR_TYPE  MESSAGE_ADDR,
					MESSAGE_SIZE_TYPE  LENGTH, 
					RETURN_CODE_TYPE * RETURN_CODE);

extern void CREATE_ERROR_HANDLER (SYSTEM_ADDRESS_TYPE ENTRY_POINT, 
				  STACK_SIZE_TYPE     STACK_SIZE, 
				  RETURN_CODE_TYPE  * RETURN_CODE); 

extern void GET_ERROR_STATUS (ERROR_STATUS_TYPE * ERROR_STATUS, 
			      RETURN_CODE_TYPE  * RETURN_CODE);

extern void RAISE_APPLICATION_ERROR (ERROR_CODE_TYPE    ERROR_CODE,
				     MESSAGE_ADDR_TYPE  MESSAGE_ADDR,
				     ERROR_MESSAGE_SIZE_TYPE LENGTH,
				     RETURN_CODE_TYPE * RETURN_CODE);

#else   /* __STDC__ */

extern void REPORT_APPLICATION_MESSAGE ();
extern void CREATE_ERROR_HANDLER (); 
extern void GET_ERROR_STATUS ();
extern void RAISE_APPLICATION_ERROR ();

#endif  /* __STDC__ */

#ifdef __cplusplus
}
#endif

#endif	/* __INCapexErrorh */

