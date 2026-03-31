/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2016年
**
** 文件名:  MemPool_Lib.c
**
** 描述:    定义了动态内存池(Memory Pool)管理库的所有函数和变量
**
** 定义的函数:
**    MemPool_Create()
**    MemPool_Alloc()
**    MemPool_Free()
**
** 设计注记:
**
** 作者:
**     王念伟, 2016年6月开始编写本文件
**
** 更改历史:
**    2016年6月6日  创建本文件
**    $Revision$
**    $Date$
**    $Author$
**    $Log$
**
**-----------------------------------------------------------
*/
#include <stdio.h>
#include <stdlib.h>
#include "MemPool_Lib.h"
#if MEMPOOL_RUNTIME_ENVIRONMENT == 2
	#include "apexSemaphore.h"
	typedef SEMAPHORE_ID_TYPE MUTEX_TYPE;
	#define MUTEX_CREATE(mutex)   do {CREATE_SEMAPHORE(CPM_Sem_Name, 1, 1, FIFO, &mutex, &CPM_Sem_retCode); CPM_Sem_Name[6]++;} while(0)
	#define MUTEX_TAKE(mutex)     if (mutex) WAIT_SEMAPHORE(mutex, INFINITE_TIME_VALUE, &CPM_Sem_retCode)
	#define MUTEX_RELEASE(mutex)  if (mutex) SIGNAL_SEMAPHORE(mutex, &CPM_Sem_retCode)
	static  SEMAPHORE_NAME_TYPE   CPM_Sem_Name = "semMPL0";
	static  RETURN_CODE_TYPE      CPM_Sem_retCode;
#elif MEMPOOL_RUNTIME_ENVIRONMENT == 1
	#include <semLib.h>
	typedef SEM_ID MUTEX_TYPE;
	#define MUTEX_CREATE(mutex)   mutex = semMCreate(SEM_Q_FIFO)
	#define MUTEX_TAKE(mutex)     if (mutex) semTake(mutex, WAIT_FOREVER)
	#define MUTEX_RELEASE(mutex)  if (mutex) semGive(mutex)
#else
	typedef int MUTEX_TYPE;
	#define MUTEX_CREATE(mutex)
	#define MUTEX_TAKE(mutex)
	#define MUTEX_RELEASE(mutex)
#endif

typedef struct
{
	void * (*Alloc)(void * const Handler);
	int (*Free)(void * const Handler, void * const Mem_Address);

	int  UnitSum;    /*动态内存池单元数量*/
	int  UnitBytes;  /*动态内存池单元长度*/
	char *Base;      /*动态内存池基地址, Base[UnitSum][UnitBytes]*/
	int  *Available; /*动态内存池可用单元存储队列地址, Available[UnitSum + 1]*/
	/*动态内存池可用单元存储队列读/写指针, Available[pR_Ava]与Available[pW_Ava]之间存储Base[]中可用单元的下标*/
	int pR_Ava, pW_Ava;
	/*多任务申请和释放动态内存池单元的互斥量*/
	MUTEX_TYPE Mutex;
} MEMPOOL_INNER_TYPE;


/*.BH-------------------------------------------------------------
**
** 函数名: MemPool_Alloc
**
** 描述: 动态内存池存储单元申请
**
** 输入参数:
**          Handler: void * const, MemPool句柄
**
** 输出参数:
**          返回值: void *, 有效, 申请到的动态内存池存储单元首地址
**                          NULL, 句柄无效或无存储单元可供申请
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
static void * MemPool_Alloc(void * const Handler)
{
	MEMPOOL_INNER_TYPE * pMemPool = (MEMPOOL_INNER_TYPE *)Handler;
	void * return_value = NULL;

	if (pMemPool)
	{
		MUTEX_TAKE(pMemPool->Mutex);
		if (pMemPool->pR_Ava != pMemPool->pW_Ava)
		{
			return_value = &pMemPool->Base[pMemPool->Available[pMemPool->pR_Ava] * pMemPool->UnitBytes];
			pMemPool->pR_Ava = (pMemPool->pR_Ava + 1) % (pMemPool->UnitSum + 1);
		}
		MUTEX_RELEASE(pMemPool->Mutex);
	}
	return return_value;
}
/* END of MemPool_Alloc */


/*.BH-------------------------------------------------------------
**
** 函数名: MemPool_Free
**
** 描述: 动态内存池存储单元释放
**
** 输入参数:
**          Handler    : void * const, MemPool句柄
**          Mem_Address: void * const, 动态内存池单元地址
**
** 输出参数:
**          返回值: int, 0~UnitSum-1, 释放的动态内存池存储单元序号
**                       -1, 句柄或动态内存池单元地址无效
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
static int MemPool_Free(void * const Handler, void * const Mem_Address)
{
	MEMPOOL_INNER_TYPE * pMemPool = (MEMPOOL_INNER_TYPE *)Handler;
	int MemPool_Serial, pW_Plus, return_value = -1;

	if (pMemPool && Mem_Address)
	{
		MemPool_Serial = (int)((char*)Mem_Address - pMemPool->Base) / pMemPool->UnitBytes;
		if ((0 <= MemPool_Serial) && (MemPool_Serial < pMemPool->UnitSum))
		{
			MUTEX_TAKE(pMemPool->Mutex);
			pW_Plus = (pMemPool->pW_Ava + 1) % (pMemPool->UnitSum + 1);
			if (pW_Plus != pMemPool->pR_Ava)
			{
				pMemPool->Available[pMemPool->pW_Ava] = MemPool_Serial;
				pMemPool->pW_Ava = pW_Plus;
				return_value = MemPool_Serial;
			}
			MUTEX_RELEASE(pMemPool->Mutex);
		}
	}
	return return_value;
}
/* END of MemPool_Free */


/*.BH-------------------------------------------------------------
**
** 函数名: MemPool_Create
**
** 描述: 动态内存池创建和初始化接口函数
**
** 输入参数:
**          Handler    : MEMPOOL_STRUCT_TYPE * const, 需初始化的动态内存池句柄
**          UnitSum    : int const, 动态内存池单元数量
**          UnitLenLong: int const, 动态内存池单元长度(单位:32位字)
**          MultiTask_Mode: int const, 多任务支持标志, 1/2个任务申请/释放动态内存为0, 多任务进行动态内存申请释放时为1
**
** 输出参数:
**          返回值: int, >= 0, 创建成功
**                         -1, 创建失败(无效参数)
**                         -2, 创建失败(未申请到MemPool存储空间)
**
** 设计注记:
**         malloc申请到的MemPool空间分布
**               char Base[UnitSum][UnitLenLong<<2]: 动态内存池存储单元空间
**               int  Available[UnitSum + 1]       : 动态内存池可用单元存储队列空间
**.EH-------------------------------------------------------------
*/
int MemPool_Create(MEMPOOL_STRUCT_TYPE * const Handler, int const UnitSum, int const UnitLenLong, int const MultiTask_Mode)
{
	MEMPOOL_INNER_TYPE *pMemPool = (MEMPOOL_INNER_TYPE*)Handler;
	int *Base, i;

	if ((pMemPool == NULL) || (UnitSum <= 1) || (UnitLenLong <= 1))
		return -1;
	if ((Base = (int*)malloc(((UnitSum * UnitLenLong) << 2) + ((UnitSum + 1) << 2))) == NULL) /*布尔表达式中设计有赋值语句*/
		return -2;

	pMemPool->Base      = (char*)Base;
	pMemPool->UnitSum   = UnitSum;
	pMemPool->UnitBytes = UnitLenLong << 2;
	pMemPool->Available = Base + (UnitSum * UnitLenLong);
	pMemPool->Alloc     = MemPool_Alloc;
	pMemPool->Free      = MemPool_Free;

	for (i = 0; i < UnitSum; i++)
		pMemPool->Available[i] = i;
	pMemPool->pR_Ava = 0, pMemPool->pW_Ava = UnitSum;
	if (MultiTask_Mode)
		MUTEX_CREATE(pMemPool->Mutex);
	else
		pMemPool->Mutex = 0;

	return 0;
}
/* END of MemPool_Create */

#undef MEMPOOL_INNER_TYPE
#undef MUTEX_TYPE
#undef MUTEX_CREATE
#undef MUTEX_TAKE
#undef MUTEX_RELEASE
#undef MEMPOOL_RUNTIME_ENVIRONMENT
