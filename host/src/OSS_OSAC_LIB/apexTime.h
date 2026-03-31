/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  apexTime.h
**
** 描述:    声明了OSAC时间管理的类型与接口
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
#ifndef __INCapexTimeh
#define __INCapexTimeh

#ifdef __cplusplus
extern "C" {
#endif

#include "apexType.h"

/* type definitions */

/* macro definitions */

/* time comnvertion macros */

/* function declarations */

#if defined(__STDC__) || defined(__cplusplus)

extern void TIMED_WAIT (SYSTEM_TIME_TYPE DELAY_TIME, 
			RETURN_CODE_TYPE * RETURN_CODE);
extern void PERIODIC_WAIT (RETURN_CODE_TYPE * RETURN_CODE);
extern void GET_TIME (SYSTEM_TIME_TYPE * SYSTEM_TIME,
		      RETURN_CODE_TYPE * RETURN_CODE);
extern void REPLENISH (SYSTEM_TIME_TYPE   BUDGET_TIME, 
                       RETURN_CODE_TYPE * RETURN_CODE);

#else   /* __STDC__ */
extern void TIMED_WAIT ();
extern void PERIODIC_WAIT ();
extern void GET_TIME ();
extern void REPLENISH ();


#endif  /* __STDC__ */


#ifdef __cplusplus
}
#endif

#endif	/* __INCapexTimeh */
