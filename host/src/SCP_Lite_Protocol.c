/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2020年
**
** 文件名:  SCP_Lite_Protocol.c
**
** 描述:    定义串行通信协议SCP(Serial Communication Protocol)精简版的所有函数和全局变量
**
** 定义的函数:
**    RT_Send_Urgent
**    RT_Send
**    RT_Recv
**    RT_Process_Message
**    RT_Get_Fault_Sum
**    RT_Send_Packet
**    RT_Recv_Packet
**    RT_Protocol_Process
**    SCP_Protocol_Init
**
** 设计注记:
**
** 作者:
**     王念伟, 2020年3月开始编写本文件
**
** 更改历史:
**    2020年3月22日  创建本文件
**    $Revision$
**    $Date$
**    $Author$
**    $Log$
**
**    RT分组格式:  I分组, PktType=0x20, 0, PktSerial, 0, Message[....Len....]
**                 S分组, PktType=0x10, 0,         0, 0, PktSerial[...Len...]
**                 M分组, PktType=0x0X, 0, WinSerial, 0
**                 Packet[...                   Len+4                    ...]
**         Datagram[...                      Len+8                       ...]
**    Frame[...                          Len+13                          ...]
**
**    BED分组格式: Message[...   Len   ...]
**                 Packet [...   Len   ...]
**         Datagram[...      Len+4     ...]
**    Frame[...          Len+9         ...]
**
**    精简版SCP作为传输层协议, 跳过网络层直接调用链路层, 适用于点对点通信场景
**    精简版SCP仅实现RT可靠传输, BED传输可由应用直接调用链路层协议实现
**-----------------------------------------------------------
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SCP_Lite_Protocol.h"
#include "MemPool_Lib.h"

#if SCP_RUNTIME_ENVIRONMENT == 2
	#include "apexSemaphore.h"
	typedef SEMAPHORE_ID_TYPE MUTEX_TYPE;
	#define MUTEX_CREATE(mutex)   do {CREATE_SEMAPHORE(CPM_Sem_Name, 1, 1, FIFO, &mutex, &CPM_Sem_retCode); CPM_Sem_Name[6]++;} while(0)
	#define MUTEX_TAKE(mutex)     if (mutex) WAIT_SEMAPHORE(mutex, INFINITE_TIME_VALUE, &CPM_Sem_retCode)
	#define MUTEX_RELEASE(mutex)  if (mutex) SIGNAL_SEMAPHORE(mutex, &CPM_Sem_retCode)
	static  SEMAPHORE_NAME_TYPE   CPM_Sem_Name = "semSCP0";
	static  RETURN_CODE_TYPE      CPM_Sem_retCode;
	#include "../OSS_OSAC_LIB/apexTime.h"
	#define Timer_Refresh(Clock) do {GET_TIME(&SystemTime_ns, &SCP_Time_retCode); Clock = (unsigned int)(SystemTime_ns / 1000000);} while(0)
	static RETURN_CODE_TYPE   SCP_Time_retCode;
#elif SCP_RUNTIME_ENVIRONMENT == 1
	#include <semLib.h>
	typedef SEM_ID MUTEX_TYPE;
	#define MUTEX_CREATE(mutex)   mutex = semMCreate(SEM_Q_FIFO)
	#define MUTEX_TAKE(mutex)     if (mutex) semTake(mutex, WAIT_FOREVER)
	#define MUTEX_RELEASE(mutex)  if (mutex) semGive(mutex)
	#define Timer_Refresh(Clock) Clock += SCP_CALLING_DELTA_TIME
#else
	typedef int MUTEX_TYPE;
	#define MUTEX_CREATE(mutex)
	#define MUTEX_TAKE(mutex)
	#define MUTEX_RELEASE(mutex)
	#define Timer_Refresh(Clock) Clock += SCP_CALLING_DELTA_TIME
#endif

#define PACKET_SERIAL_RANGE 256  /*分组序号范围, 范围0~255*/
#define WINDOW_WIDTH        128  /*窗口宽度, 不超过分组序号范围的一半*/

#define SEND_STATUS_WAITING    0x00 /*已滑出发送窗口或发送窗口中但尚未写入有效分组的状态*/
#define SEND_STATUS_SENDING    0x01 /*发送窗口中数据分组的状态, 等待发送*/
#define SEND_STATUS_COUNTING   0x02 /*发送窗口中数据分组的状态, 已发送等待确认*/
#define SEND_STATUS_ACKED      0x03 /*发送窗口中数据分组的状态, 已确认*/
#define SEND_STATUS_RESENDING  0x11 /*发送窗口中数据分组的状态, 等待重发*/
#define SEND_STATUS_RECOUNTING 0x12 /*发送窗口中数据分组的状态, 已重发等待确认*/

#define MAINTAIN_PACKET_CONNECTION_KEEPING 0x00 /*维护分组, 连接保持(用以在无信息分组传送的周期内通知对方当前连接仍保持)*/
#define MAINTAIN_PACKET_REQUEST_INITIAL    0x01 /*维护分组, 连接请求-建立连接(连接未建立)*/
#define MAINTAIN_PACKET_REQUEST_RESUME     0x02 /*维护分组, 连接请求-恢复连接(连接失效)*/
#define MAINTAIN_PACKET_RESPONSE_INITIAL   0x03 /*维护分组, 连接响应-建立连接(连接未建立)*/
#define MAINTAIN_PACKET_RESPONSE_RESUME    0x04 /*维护分组, 连接响应-恢复连接(连接失效)*/
#define SUPERVISORY_PACKET                 0x10 /*监控分组*/
#define INFORMATION_PACKET                 0x20 /*信息分组*/

#define CONNECTION_INIT  -1 /*连接尚未建立*/
#define CONNECTION_DOWN   0 /*连接建立后失效*/
#define CONNECTION_WAIT   1 /*主机端连接初建立,等待I分组切换为完全建立(此时不可发送I分组)*/
#define CONNECTION_ACTIVE 2 /*连接完全建立*/

#define RTO_MAX  4000 /*超时重传最大时间, 单位ms*/
#define RTO_MIN  100  /*超时重传最小时间, 单位ms*/

#define ALIVE_KEEP    1000 /*连接失效判断时限, 单位ms*/
#define ALIVE_REFRESH  800 /*连接保活时限, 单位ms(ALIVE_REFRESH略小于ALIVE_KEEP以保证维持连接*/

typedef struct
{
	/*.BH-------------------------------------------------------------
	**
	** 函数名: Send
	**
	** 描述: TSS发送函数
	**
	** 输入参数:
	**          Handler : void * const, TSS句柄
	**          Payload : void * const, 发送数据指针
	**          LenBytes: int const, 发送数据长度
	**
	** 输出参数:
	**          返回值: int, >  0, 发送成功(返回发送数据长度, 单位:BYTE)
	**                         -1, 句柄无效
	**                         -2, Payload为空或LenBytes小于1
	**                      <= -3, 其他异常
	**
	** 设计注记:
	**
	**.EH-------------------------------------------------------------
	*/
	int (*Send)(void * const Handler, void * const Payload, int const LenBytes);

	/*.BH-------------------------------------------------------------
	**
	** 函数名: Recv
	**
	** 描述: TSS接收函数
	**
	** 输入参数:
	**          Handler : void * const, TSS句柄
	**          Buffer  : void * const, 存放接收数据的缓存指针
	**          MaxBytes: int const, Buffer的最大容量
	**
	** 输出参数:
	**          返回值: int, >= 1, 实际获取到的数据长度(单位:BYTE)
	**                          0, 无数据可接收
	**                         -1, 句柄无效
	**                         -2, Buffer为空或MaxBytes长度不足
	**                       <=-3, 其他异常
	**
	** 设计注记:
	**
	**.EH-------------------------------------------------------------
	*/
	int (*Recv)(void * const Handler, void * const Buffer, int const MaxBytes);
} TSS_HANDLER_TYPE;

typedef struct
{
	MUTEX_TYPE Mutex_Packet;   /*多任务访问发送分组缓存的互斥量*/

	int Max_Message_LenBytes; /*最大消息长度*/
	MEMPOOL_STRUCT_TYPE PktBuf_MemPool; /*发送分组缓存池*/
	int PktBuf_Sum; /*缓存单元数量*/
	/*紧急I分组 普通I分组的缓存地址队列[Send.PktBuf_Sum + 1], 及队列的读pR和写pW指针*/
	unsigned char **Queue_Urgent_I_ptr_PktBuf, **Queue_Normal_I_ptr_PktBuf;
	unsigned int    pR_Q_UI_Pkt,  pW_Q_UI_Pkt,   pR_Q_NI_Pkt,  pW_Q_NI_Pkt;

	/*I分组的发送队列中每个I分组的状态, 1-等待发送 2-已发送等待确认 3-已确认 0x11-等待重发 0x12-已重发等待确认 其他-发送窗口外或等待写入分组*/
	unsigned char Packet_Status[PACKET_SERIAL_RANGE];
	unsigned char *Packet_Buffer[WINDOW_WIDTH]; /*I分组的发送队列及队列的读写指针*/
	unsigned short Packet_Length[WINDOW_WIDTH]; /*I分组的发送队列中每个I分组的长度*/
	unsigned short Packet_SendTime[WINDOW_WIDTH]; /*I分组的发送队列中每个I分组的发送时刻(LSB:1ms), 用于数据分组确认时计算RTT(重传时不计算)*/

	unsigned char S_Packet_Buffer[WINDOW_WIDTH + 13], S_Packet_Index, pRead_I, pWrite_I; /*S确认分组及指针, 队列Packet_Status[]的读写指针*/
	unsigned char ReSend_Error_Counter, SendBuf_Error_Counter, Output_Error_Counter; /*重发计数, 发送分组缓存申请失败计数, 发送输出接口错误计数*/
} SEND_STRUCT_TYPE;

typedef struct
{
	unsigned char *Packet_Buffer[WINDOW_WIDTH]; /*I分组消息的缓存地址(为空表示未接收)*/
	unsigned char *Queue_Message_Buffer[PACKET_SERIAL_RANGE]; /*已接收待应用处理的消息地址队列*/
	unsigned char Window_Border, pR_Q_Msg, pW_Q_Msg; /*接收窗口起始, 队列Queue_Message_Buffer[]的读写指针*/
	unsigned char Input_Error_Counter, AckSum_Error_Counter, MsgQue_Error_Counter; /*接收输入接口错误计数 S分组响应I分组数量异常故障计数 消息地址队列满故障计数*/

	MEMPOOL_STRUCT_TYPE PktBuf_MemPool; /*接收分组缓存池*/
	int Buffer_Unit_LenBytes; /*缓存单元大小, 取MAX(应用消息最大长度, WINDOW_WIDTH(最长监控分组))+4*/
	unsigned char *Current_Packet_Buffer; /*当前分组的缓存地址(动态申请)*/
	unsigned char *Default_Packet_Buffer; /*预留缓存空间, 在Current_Packet_Buffer申请失败时进行分组处理, 但处理得到的消息不向应用上报*/
} RECV_STRUCT_TYPE;

typedef struct
{
	int (*Send)(void * const Handler, void * const Payload, int const LenBytes);
	int (*Recv)(void * const Handler, void * const Buffer,  int const MaxBytes);

	int (*Send_Urgent)(void * const Handler, void * const Message, int const LenBytes);

	int (*Protocol_Process)(void * const Handler, int (*Message_Process_Func)(void * const Handler, unsigned char * const Message, int const LenBytes), void * const Message_Process_Handler);
	int (*Get_Fault_Sum)(void * const Handler, unsigned int const Fault_Index);

	char Host_Flag, dummy; /*主从标志, 0-从机 其余-主机*/
	signed char Connection_Status; /*连接状态, <0-连接未建立 0-连接建立后失效 1-主机端连接初建立,等待I分组切换为完全建立(此时不可发送I分组) >1-连接完全建立*/
	char Connection_Response; /*连接响应标志,仅主机使用, 1-有效*/

	unsigned int SystemClock; /*系统时钟, 单位ms*/
	short RTO; /*Retransmission Time Out, 超时重传时间, 单位ms, 初始化为(RTO_MAX>>2), 根据网络情况由RTTs和RTTd实时调整*/
	short RTTs, RTTd; /*Round Trip Time (smooth/delta), 加权平均往返时间, 加权往返时间偏差, 单位ms*/
	short RTO_Timer; /*重传计时器, 单位ms   同时取代Connection_Request_Count*/

	unsigned char CWnd, ssthresh; /*拥塞窗口(Congestion Window)  慢速启动(Slow Start)与拥塞避免(Congestion Avoidance)的切换点阀值*/
	short RTTc; /*拥塞避免往返时间, 单位ms*/

	short Alive_Timer; /*连接监控计时器, 单位ms  取代Connection_Monitor_Count*/
	short Alive_Refresh_Timer; /*连接保活计时器, 单位ms*/
	
	SEND_STRUCT_TYPE SendData;
	RECV_STRUCT_TYPE RecvData;

	TSS_HANDLER_TYPE *IO_Handler; /*链路层IO句柄*/
} RT_INNER_TYPE;


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Send
**
** 描述: 发送应用消息函数
**
** 输入参数:
**          Handler : void * const, RT句柄
**          Message : void * const, 待写入消息数据指针
**          LenBytes: int const, 消息长度
**
** 输出参数:
**          返回值: int, >  0, 发送成功(返回发送消息长度, 单位:BYTE)
**                         -1, 句柄无效
**                         -2, Message为空或LenBytes小于1
**                         -3, 发送缓存已满
**
** 设计注记:
**          在RT_Protocol_Process()返回值小于等于0时(即连接无效),不建议调用RT_Send()写入紧急消息和普通消息
**.EH-------------------------------------------------------------
*/
#define MESSAGE_to_PACKET  \
	do  \
	{  \
		if (Handler == NULL)  \
			return -1;  \
		pSend = &((RT_INNER_TYPE*)Handler)->SendData;  \
		if ((Message == NULL) || (LenBytes < 1) || (LenBytes > pSend->Max_Message_LenBytes))  \
			return -2;  \
		if ((ptr_PktBuf = (unsigned char*)pSend->PktBuf_MemPool.Alloc(&pSend->PktBuf_MemPool)) == NULL) /*布尔表达式中有赋值语句*/  \
		{  \
			pSend->SendBuf_Error_Counter = (pSend->SendBuf_Error_Counter == 255) ? 255 : (pSend->SendBuf_Error_Counter + 1);  \
			return -3;  \
		}  \
		ptr_PktBuf += 8;  \
		ptr_PktBuf[0] = (unsigned char)(LenBytes);  \
		ptr_PktBuf[2] = (unsigned char)(LenBytes >> 8);  \
		ptr_PktBuf[1] = 0, ptr_PktBuf[3] = 0;  \
		memcpy(&ptr_PktBuf[4], Message, LenBytes);  \
	} while (0)
static int RT_Send_Urgent(void * const Handler, void * const Message, int const LenBytes)
{
	SEND_STRUCT_TYPE *pSend;
	unsigned char *ptr_PktBuf;

	MESSAGE_to_PACKET;
	/*将该分组序号写入对应分组队列: 由于xxx_PktBuf[]的最大容纳量均为pSend->PktBuf_Sum,与PktBuf_MemBlk长度一致,因此只要能申请到内存块,xxx_PktBuf[]中就有空间写入*/
	MUTEX_TAKE(pSend->Mutex_Packet);
	pSend->Queue_Urgent_I_ptr_PktBuf[pSend->pW_Q_UI_Pkt] = ptr_PktBuf;
	pSend->pW_Q_UI_Pkt = (pSend->pW_Q_UI_Pkt + 1) % (pSend->PktBuf_Sum + 1);
	MUTEX_RELEASE(pSend->Mutex_Packet);
	return LenBytes;
}
/* END of RT_Send_Urgent */

static int RT_Send(void * const Handler, void * const Message, int const LenBytes)
{
	SEND_STRUCT_TYPE *pSend;
	unsigned char *ptr_PktBuf;

	MESSAGE_to_PACKET;
	MUTEX_TAKE(pSend->Mutex_Packet);
	pSend->Queue_Normal_I_ptr_PktBuf[pSend->pW_Q_NI_Pkt] = ptr_PktBuf;
	pSend->pW_Q_NI_Pkt = (pSend->pW_Q_NI_Pkt + 1) % (pSend->PktBuf_Sum + 1);
	MUTEX_RELEASE(pSend->Mutex_Packet);
	return LenBytes;
}
/* END of RT_Send */
#undef MESSAGE_to_PACKET


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Recv
**
** 描述: 接收应用消息接口函数
**
** 输入参数:
**          Handler : void * const, RT句柄
**          Buffer  : void * const, 存放应用消息的缓存指针
**          MaxBytes: int const, Buffer的最大容量
**
** 输出参数:
**          返回值: int, >= 1, 实际获取到的消息长度(单位:BYTE)
**                          0, 无消息可接收
**                         -1, 句柄无效
**                         -2, Buffer为空或MaxBytes长度不足
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
static int RT_Recv(void * const Handler, void * const Buffer, int const MaxBytes)
{
	RT_INNER_TYPE *pRT = (RT_INNER_TYPE*)Handler;
	RECV_STRUCT_TYPE *pRecv;
	unsigned char *ptr_Packet;
	int return_value = 0;

	if (pRT == NULL)
		return -1;
	if ((Buffer == NULL) || (MaxBytes < 1))
		return -2;
	pRecv = &pRT->RecvData;
	if (pRecv->pR_Q_Msg != pRecv->pW_Q_Msg)
	{
		ptr_Packet = pRecv->Queue_Message_Buffer[pRecv->pR_Q_Msg];
		return_value = ptr_Packet[0] + (ptr_Packet[1] << 8);
		if (MaxBytes >= return_value)
			memcpy(Buffer, ptr_Packet + 4, return_value);
		else
			return_value = -1;
		pRecv->PktBuf_MemPool.Free(&pRecv->PktBuf_MemPool, ptr_Packet);
		pRecv->pR_Q_Msg++;
	}
	return return_value;
}
/* END of RT_Recv */


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Process_Message
**
** 描述: 接收应用消息处理接口函数
**
** 输入参数:
**          pRT                    : RT_INNER_TYPE * const, RT句柄
**          Message_Process_Func() : int *, 上层消息处理函数指针
**          Message_Process_Handler: void * const, Message_Process_Func()调用的处理句柄
**
** 输出参数: 无
**
** 设计注记:
**          int (*Message_Process_Func)()返回值小于0时,表示此次处理未成功,上层要求SCP继续保留该数据缓存单元,不要回收给ARP
**             保留缓存单元,可能导致ARP对应socket的Queue_Exchange_Datagram[]满(最多255);ARP抛弃该socket的后续数据报,使得该SCP连接进行拥塞控制以适应上层的处理速度
**.EH-------------------------------------------------------------
*/
static void RT_Process_Message(RT_INNER_TYPE * const pRT,
			int (*Message_Process_Func)(void * const Handler, unsigned char * const Message, int const LenBytes), void * const Message_Process_Handler)
{
	RECV_STRUCT_TYPE *pRecv = &pRT->RecvData;
	unsigned char *ptr_Packet, pR_Q_Msg, pW_Q_Msg;

	for (pR_Q_Msg = pRecv->pR_Q_Msg, pW_Q_Msg = pRecv->pW_Q_Msg; pR_Q_Msg != pW_Q_Msg; pR_Q_Msg++)
	{
		ptr_Packet = pRecv->Queue_Message_Buffer[pR_Q_Msg];
		if ((*Message_Process_Func)(Message_Process_Handler, ptr_Packet + 4, ptr_Packet[0] + (ptr_Packet[1] << 8)) >= 0)
			pRecv->PktBuf_MemPool.Free(&pRecv->PktBuf_MemPool, ptr_Packet);
		else
			break;
	}
	pRecv->pR_Q_Msg = pR_Q_Msg;
}
/* END of RT_Process_Message */


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Get_Fault_Sum
**
** 描述: 获取连接故障信息
**
** 输入参数:
**          Handler    : void * const, RT句柄
**          Fault_Index: unsigned int const, 故障标识, 0-重发计数, 1-发送分组缓存申请失败计数, 2-发送输出接口错误计数, 3-接收输入接口错误计数, 4-S分组响应I分组数量异常故障计数, 5-消息地址队列满故障计数
**
** 输出参数:
**          返回值: int, >= 0, 相应故障数量
**                         -1, 无效参数
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
static int RT_Get_Fault_Sum(void * const Handler, unsigned int const Fault_Index)
{
	RT_INNER_TYPE *pRT = (RT_INNER_TYPE*)Handler;

	if ((pRT == NULL) || (Fault_Index > RT_FAULT_MSGQUE))
		return -1;
	else if (Fault_Index == RT_FAULT_RESEND)
		return pRT->SendData.ReSend_Error_Counter;
	else if (Fault_Index == RT_FAULT_SENDBUF)
		return pRT->SendData.SendBuf_Error_Counter;
	else if (Fault_Index == RT_FAULT_OUTPUT)
		return pRT->SendData.Output_Error_Counter;
	else if (Fault_Index == RT_FAULT_INPUT)
		return pRT->RecvData.Input_Error_Counter;
	else if (Fault_Index == RT_FAULT_ACKSUM)
		return pRT->RecvData.AckSum_Error_Counter;
	else/* if (Fault_Index == RT_FAULT_MSGQUE)*/
		return pRT->RecvData.MsgQue_Error_Counter;
}
/* END of RT_Get_Fault_Sum */


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Send_Packet
**
** 描述: 组织并发送分组
**
** 输入参数:
**          pRT        : RT_INNER_TYPE * const, RT句柄
**          Time_Passed: int const, 上次调用后过去的时间, 单位ms
**
** 输出参数: 无
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
static void RT_Send_Packet(RT_INNER_TYPE * const pRT, int const Time_Passed)
{
#define SEND_M_PACKET(M_Type)  \
	do  \
	{  \
		M_Packet[8] = (M_Type);  \
		M_Packet[10] = pSend_Read;  \
		M_Packet[9] = 0, M_Packet[11] = 0;  \
		if ((Packet_Length = pRT->IO_Handler->Send(pRT->IO_Handler, &M_Packet[8], 4)) <= 0) /*布尔表达式中有赋值语句*/  \
			pSend->Output_Error_Counter = (pSend->Output_Error_Counter == 255) ? 255 : (pSend->Output_Error_Counter + 1);  \
	} while (0)
	SEND_STRUCT_TYPE *pSend = &pRT->SendData;
	unsigned char M_Packet[13], *ptr_Packet, pSend_Read, pSend_Write, Window, i;
	unsigned int pR_Q_UI_Pkt, pW_Q_UI_Pkt, pR_Q_NI_Pkt, pW_Q_NI_Pkt;
	int Packet_Sended = 0, Packet_Length;

	pSend_Read = pSend->pRead_I, pSend_Write = pSend->pWrite_I;
	if (pRT->RTO_Timer > 0)
	{
		if (pRT->RTO_Timer <= Time_Passed)
		{
			if (pRT->Connection_Status == CONNECTION_ACTIVE) /*连接完全建立下超时, 进入慢启动*/
			{
				pRT->RTO <<= 1; /*RTO指数退避*/
				if (pRT->RTO > RTO_MAX)
					pRT->RTO = RTO_MAX;
				pRT->RTTs = -1;
				pRT->ssthresh = (pRT->CWnd > 4) ? (pRT->CWnd >> 1) : 2;
				pRT->CWnd = 1;
				pRT->RTO_Timer = 0;
				for (i = pSend_Read; (pSend->Packet_Status[i] != SEND_STATUS_SENDING) && (i != pSend_Write); i++)
					if (pSend->Packet_Status[i] != SEND_STATUS_ACKED)
						pSend->Packet_Status[i] = SEND_STATUS_RESENDING;
			}
			else if (!pRT->Host_Flag)
			{	/*将发送窗口中的数据分组状态改为待发送, 便于连接恢复时重发该分组*/
				for (i = pSend_Read; i != pSend_Write; i++)
					pSend->Packet_Status[i] = SEND_STATUS_SENDING;
				SEND_M_PACKET((pRT->Connection_Status == CONNECTION_INIT) ? MAINTAIN_PACKET_REQUEST_INITIAL : MAINTAIN_PACKET_REQUEST_RESUME);
				pRT->RTO_Timer = (Packet_Length > 0) ? pRT->RTO : 1;
				pRT->Alive_Refresh_Timer = ALIVE_REFRESH; /*从端从发送连接请求开始激活保活计时器*/
				Packet_Sended = 1;
			}
		}
		else
			pRT->RTO_Timer -= Time_Passed;
	}

	if (pRT->Connection_Status == CONNECTION_ACTIVE)
	{
		/*发送S确认分组*/
		if (pSend->S_Packet_Index > 0)
		{
			if (pRT->IO_Handler->Send(pRT->IO_Handler, pSend->S_Packet_Buffer + 8, pSend->S_Packet_Index + 4) <= 0)
				pSend->Output_Error_Counter = (pSend->Output_Error_Counter == 255) ? 255 : (pSend->Output_Error_Counter + 1);
			else
			{
				pSend->S_Packet_Index = 0;
				Packet_Sended = 1;
			}
		}
		/*将I分组的发送队列中信息分组补充到发送窗口中*/
		Window = pSend_Read + pRT->CWnd;
		if (   ((pSend_Read < Window) && ((pSend_Read <= pSend_Write) && (pSend_Write < Window)))
			|| ((pSend_Read > Window) && ((pSend_Read <= pSend_Write) || (pSend_Write < Window)))  )
		{
			pR_Q_UI_Pkt = pSend->pR_Q_UI_Pkt, pW_Q_UI_Pkt = pSend->pW_Q_UI_Pkt;
			pR_Q_NI_Pkt = pSend->pR_Q_NI_Pkt, pW_Q_NI_Pkt = pSend->pW_Q_NI_Pkt;
			for (; pSend_Write != Window; pSend_Write++)
			{
				if (pR_Q_UI_Pkt != pW_Q_UI_Pkt)
				{
					ptr_Packet = pSend->Queue_Urgent_I_ptr_PktBuf[pR_Q_UI_Pkt];
					pR_Q_UI_Pkt = (pR_Q_UI_Pkt + 1) % (pSend->PktBuf_Sum + 1);
				}
				else if (pR_Q_NI_Pkt != pW_Q_NI_Pkt)
				{
					ptr_Packet = pSend->Queue_Normal_I_ptr_PktBuf[pR_Q_NI_Pkt];
					pR_Q_NI_Pkt = (pR_Q_NI_Pkt + 1) % (pSend->PktBuf_Sum + 1);
				}
				else
					break;
				pSend->Packet_Length[pSend_Write & ~WINDOW_WIDTH] = ptr_Packet[0] + (ptr_Packet[2] << 8) + 4;
				ptr_Packet[0] = INFORMATION_PACKET;
				ptr_Packet[2] = pSend_Write; /*I分组序号*/
				pSend->Packet_Buffer[pSend_Write & ~WINDOW_WIDTH] = ptr_Packet;
				pSend->Packet_Status[pSend_Write] = SEND_STATUS_SENDING;
			}
			pSend->pWrite_I = pSend_Write;
			pSend->pR_Q_UI_Pkt = pR_Q_UI_Pkt, pSend->pR_Q_NI_Pkt = pR_Q_NI_Pkt;
		}
		/*发送I分组*/
		for (i = pSend_Read; (i != Window) && (i != pSend_Write); i++)
			if ((pSend->Packet_Status[i] == SEND_STATUS_SENDING) || (pSend->Packet_Status[i] == SEND_STATUS_RESENDING))
			{
				if (pRT->IO_Handler->Send(pRT->IO_Handler, pSend->Packet_Buffer[i & ~WINDOW_WIDTH], pSend->Packet_Length[i & ~WINDOW_WIDTH]) > 0)
				{
					pSend->Packet_Status[i] = (pSend->Packet_Status[i] == SEND_STATUS_SENDING) ? SEND_STATUS_COUNTING : SEND_STATUS_RECOUNTING;
					pSend->Packet_SendTime[i & ~WINDOW_WIDTH] = (unsigned short)pRT->SystemClock;
					if (pRT->RTO_Timer <= 0)
						pRT->RTO_Timer = pRT->RTO;
					Packet_Sended = 1;
				}
				else
				{
					pSend->Output_Error_Counter = (pSend->Output_Error_Counter == 255) ? 255 : (pSend->Output_Error_Counter + 1);
					break;
				}
			}
	}
	else if (pRT->Connection_Response)
	{
		/*将发送窗口中的数据分组状态改为待发送, 便于连接恢复时重发该分组*/
		for (i = pSend_Read; i != pSend_Write; i++)
			pSend->Packet_Status[i] = SEND_STATUS_SENDING;
		SEND_M_PACKET((pRT->Connection_Status == CONNECTION_INIT) ? MAINTAIN_PACKET_RESPONSE_INITIAL : MAINTAIN_PACKET_RESPONSE_RESUME);
		if (Packet_Length > 0)
		{
			pRT->Connection_Response = 0;
			pRT->Connection_Status = CONNECTION_WAIT;
			pRT->Alive_Refresh_Timer = ALIVE_REFRESH; /*主端从发送连接响应开始激活保活计时器*/
			Packet_Sended = 1;
		}
	}

	if (pRT->Alive_Refresh_Timer > 0)
	{
		if (Packet_Sended)
			pRT->Alive_Refresh_Timer = ALIVE_REFRESH;
		else if (pRT->Alive_Refresh_Timer > Time_Passed)
			pRT->Alive_Refresh_Timer -= Time_Passed;
		else /*连接保活计时器超时, 发送连接保持M分组*/
		{
			SEND_M_PACKET(MAINTAIN_PACKET_CONNECTION_KEEPING);
			pRT->Alive_Refresh_Timer = (Packet_Length > 0) ? ALIVE_REFRESH : 1;
		}
	}
}
/* END of RT_Send_Packet */


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Recv_Packet
**
** 描述: 接收并处理分组
**
** 输入参数:
**          pRT        : RT_INNER_TYPE * const, RT句柄
**          Time_Passed: int const, 上次调用后过去的时间, 单位ms
**
** 输出参数: 无
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
static void RT_Recv_Packet(RT_INNER_TYPE * const pRT, int const Time_Passed)
{
#define ADJUST_RECEIVE_WINDOW /*调整接收窗口*/  \
	do  \
	{  \
		Window_Border = Peer_Send_Window;  \
		for (i = 0; i < WINDOW_WIDTH; i++)  \
		{  \
			pRecv->PktBuf_MemPool.Free(&pRecv->PktBuf_MemPool, pRecv->Packet_Buffer[i]);  \
			pRecv->Packet_Buffer[i] = NULL;  \
		}  \
	} while (0)
	SEND_STRUCT_TYPE *pSend = &pRT->SendData;
	RECV_STRUCT_TYPE *pRecv = &pRT->RecvData;
	unsigned char *S_Packet = &(pSend->S_Packet_Buffer[12]), *p_Packet, Window_Border, Packet_Type, Serial, Peer_Send_Window, pSend_Read, pSend_Write, i;
	int Packet_Recved = 0, Length, RTT, RTTd;

	Window_Border = pRecv->Window_Border, pSend_Read = pSend->pRead_I, pSend_Write = pSend->pWrite_I;
	if (pRecv->Current_Packet_Buffer == NULL)
		pRecv->Current_Packet_Buffer = (unsigned char*)pRecv->PktBuf_MemPool.Alloc(&pRecv->PktBuf_MemPool);
	p_Packet = pRecv->Current_Packet_Buffer ? pRecv->Current_Packet_Buffer : pRecv->Default_Packet_Buffer;
	while ((Length = pRT->IO_Handler->Recv(pRT->IO_Handler, p_Packet, pRecv->Buffer_Unit_LenBytes)) >= 4)
	{
		Length -= 4;
		Packet_Type = p_Packet[0];
		if (Packet_Type == INFORMATION_PACKET) /*信息分组 I分组*/
		{
			if (pRT->Connection_Status >= CONNECTION_WAIT)
			{
				pRT->Connection_Status = CONNECTION_ACTIVE; /*HOST端连接状态由初建立(如果当前是)切换为完全建立*/
				Packet_Recved |= 1; /*所有通过校验的分组均可重置连接监控计时器*/
				Serial = p_Packet[2];
				if (pSend->S_Packet_Index < WINDOW_WIDTH) /*无论I分组是否在接收窗口内 || I分组是否已接收, 均生成确认S分组*/
					S_Packet[pSend->S_Packet_Index++] = Serial;
				else
					pRecv->AckSum_Error_Counter = (pRecv->AckSum_Error_Counter == 255) ? 255 : (pRecv->AckSum_Error_Counter + 1);
				if ((unsigned char)(Serial + PACKET_SERIAL_RANGE - Window_Border) < WINDOW_WIDTH)
				{
					Serial &= ~WINDOW_WIDTH; /*转化为接收窗口内序号*/
					if (pRecv->Packet_Buffer[Serial] == NULL) /*避免重发造成重复接收引起内存泄露*/
					{
						if (pRecv->Current_Packet_Buffer)
						{
							p_Packet[0] = (unsigned char)(Length);
							p_Packet[1] = (unsigned char)(Length >> 8);
							pRecv->Packet_Buffer[Serial] = p_Packet;
						}
						pRecv->Current_Packet_Buffer = (unsigned char*)pRecv->PktBuf_MemPool.Alloc(&pRecv->PktBuf_MemPool);
						p_Packet = pRecv->Current_Packet_Buffer ? pRecv->Current_Packet_Buffer : pRecv->Default_Packet_Buffer;
					}
				}
			}
		}
		else if (Packet_Type == SUPERVISORY_PACKET) /*监控分组 S分组*/
		{
			if (pRT->Connection_Status == CONNECTION_ACTIVE)
			{
				p_Packet += 4;
				Packet_Recved |= 1; /*所有通过校验的分组均可重置连接监控计时器*/
				for (i = 0; i < Length; i++)
				{
					Serial = p_Packet[i];
					if (   (pSend->Packet_Status[Serial] == SEND_STATUS_COUNTING)     /*已发送, 收到确认*/
						|| (pSend->Packet_Status[Serial] == SEND_STATUS_RECOUNTING)   /*重发送, 收到确认(之前的确认延迟到达/重发的确认)*/
						|| (pSend->Packet_Status[Serial] == SEND_STATUS_RESENDING)  ) /*重发等待中, 之前的确认延迟到达*/
					{
						if (pSend->Packet_Status[Serial] == SEND_STATUS_COUNTING) /*非重传I分组调整RTO*/
						{
							RTT = (pRT->SystemClock - pSend->Packet_SendTime[Serial & ~WINDOW_WIDTH]) & 0x7FFF; /*RTTs为有符号16位, 故取低15位*/
							if (pRT->RTTs < 0) /*第一次*/
							{
								pRT->RTTs = RTT;
								pRT->RTTd = RTT >> 1;
							}
							else
							{
								RTTd = (RTT > pRT->RTTs) ? (RTT - pRT->RTTs) : (pRT->RTTs - RTT);
								pRT->RTTd = (RTTd < pRT->RTTd) ? ((31 * pRT->RTTd + RTTd) >> 5 /*抑制RTTd减小*/) : ((3 * pRT->RTTd + RTTd) >> 2);
								pRT->RTTs = (7 * pRT->RTTs + RTT) >> 3;
							}
							pRT->RTO = pRT->RTTs + ((RTO_MIN > (pRT->RTTd << 2)) ? RTO_MIN : (pRT->RTTd << 2));
							if (pRT->RTO > RTO_MAX)
								pRT->RTO = RTO_MAX;
						}
						pSend->Packet_Status[Serial] = SEND_STATUS_ACKED;
						Packet_Recved |= 2; /*收到新的分组确认*/
						if (pRT->CWnd < pRT->ssthresh) /*慢速启动*/
						{
							pRT->CWnd++;
							pRT->RTTc = pRT->RTTs + Time_Passed; /*+Time_Passed补偿慢速启动->拥塞避免时刻的无效计时*/
						}
					}
				}
			}
		}
		else /*维护分组 M分组*/
		{
			Packet_Recved |= 1; /*所有通过校验的分组均可重置连接监控计时器*/
			Peer_Send_Window = p_Packet[2];
			if (Packet_Type == MAINTAIN_PACKET_CONNECTION_KEEPING)
			{
				if (pRT->Connection_Status >= CONNECTION_WAIT)
					pRT->Connection_Status = CONNECTION_ACTIVE;
			}
			else if (pRT->Host_Flag)
			{
				if ((Packet_Type == MAINTAIN_PACKET_REQUEST_INITIAL) || (Packet_Type == MAINTAIN_PACKET_REQUEST_RESUME))
				{
					/*同步接收窗口:  连接请求-建立连接(对方未建立过连接)  或  本方未建立过连接  或  双方曾连接过但窗口匹配异常(对方发送窗口领先于本方接收窗口) */
					if ((Packet_Type == MAINTAIN_PACKET_REQUEST_INITIAL) || (pRT->Connection_Status == CONNECTION_INIT) || (((Peer_Send_Window + PACKET_SERIAL_RANGE - Window_Border) % PACKET_SERIAL_RANGE) < WINDOW_WIDTH))
						ADJUST_RECEIVE_WINDOW;
					pRT->Connection_Response = 1;
					pRT->Connection_Status = (pRT->Connection_Status != CONNECTION_INIT) ? CONNECTION_DOWN : CONNECTION_INIT;
					pRT->RTO_Timer = 0;
					pRT->Alive_Timer = ALIVE_KEEP; /*激活监控计时器*/
					pRT->CWnd = 1;
					pRT->RTTs = -1;
				}
			}
			else
			{
				if ((Packet_Type == MAINTAIN_PACKET_RESPONSE_INITIAL) || (Packet_Type == MAINTAIN_PACKET_RESPONSE_RESUME))
				{
					/*同步接收窗口:  连接响应-建立连接(对方未建立过连接)  或  本方未建立过连接  或  双方曾连接过但窗口匹配异常(对方发送窗口领先于本方接收窗口) */
					if ((Packet_Type == MAINTAIN_PACKET_RESPONSE_INITIAL) || (pRT->Connection_Status == CONNECTION_INIT) || (((Peer_Send_Window + PACKET_SERIAL_RANGE - Window_Border) % PACKET_SERIAL_RANGE) < WINDOW_WIDTH))
						ADJUST_RECEIVE_WINDOW;
					pRT->Connection_Status = CONNECTION_ACTIVE;
					pRT->RTO_Timer = 0;
					pRT->Alive_Timer = ALIVE_KEEP; /*激活监控计时器*/
					pRT->CWnd = 1;
					pRT->RTTs = -1;
				}
			}
		}
	}
	if (Length < 0)
		pRecv->Input_Error_Counter = (pRecv->Input_Error_Counter == 255) ? 255 : (pRecv->Input_Error_Counter + 1);

	if (pRT->CWnd >= pRT->ssthresh) /*拥塞避免*/
	{
		pRT->RTTc -= Time_Passed;
		if (pRT->RTTc <= 0)
		{
			if (pRT->CWnd < WINDOW_WIDTH)
				pRT->CWnd++;
			pRT->RTTc = pRT->RTTs;
		}
	}

	if (Packet_Recved & 2) /*收到新的分组确认*/
	{
		/*滑动发送窗口*/
		for (; (pSend->Packet_Status[pSend_Read] == SEND_STATUS_ACKED) && (pSend_Read != pSend_Write); pSend_Read++)
		{
			pSend->Packet_Status[pSend_Read] = SEND_STATUS_WAITING;
			pSend->PktBuf_MemPool.Free(&pSend->PktBuf_MemPool, pSend->Packet_Buffer[pSend_Read & ~WINDOW_WIDTH]);
		}
		pSend->pRead_I = pSend_Read;
		if (pSend_Read != pSend_Write) /*快速恢复(相应的快速重传由SARQ实现)*/
		{
			for (pSend_Write--; (pSend->Packet_Status[pSend_Write] != SEND_STATUS_ACKED) && (pSend_Write != pSend_Read); pSend_Write--);
			for (Length = 0; pSend_Read != pSend_Write; pSend_Read++)
			{
				if (pSend->Packet_Status[pSend_Read] == SEND_STATUS_COUNTING) /*快速恢复只能执行一次*/
				{
					pSend->Packet_Status[pSend_Read] = SEND_STATUS_RESENDING;
					pSend->ReSend_Error_Counter = (pSend->ReSend_Error_Counter == 255) ? 255 : (pSend->ReSend_Error_Counter + 1);
					Length++;
				}
			}
			if (Length)
			{
				pRT->ssthresh = (pRT->CWnd > 4) ? (pRT->CWnd >> 1) : 2;
				pRT->CWnd = pRT->ssthresh;
			}
		}
		if ((pSend->pRead_I != pSend->pWrite_I) && (pSend->Packet_Status[pSend->pRead_I] != SEND_STATUS_SENDING)) /*发送窗口中是否还有发送中的分组*/
			pRT->RTO_Timer = pRT->RTO;
		else
			pRT->RTO_Timer = 0;
	}
	
	/*处理接收到的I分组并滑动接收窗口*/
	for (i = Window_Border & ~WINDOW_WIDTH; pRecv->Packet_Buffer[i] != NULL; Window_Border++, i = Window_Border & ~WINDOW_WIDTH)
	{
		if ((unsigned char)(pRecv->pW_Q_Msg + 1) != pRecv->pR_Q_Msg)
		{
			pRecv->Queue_Message_Buffer[pRecv->pW_Q_Msg++] = pRecv->Packet_Buffer[i];
			pRecv->Packet_Buffer[i] = NULL;
		}
		else
		{
			pRecv->MsgQue_Error_Counter = (pRecv->MsgQue_Error_Counter == 255) ? 255 : (pRecv->MsgQue_Error_Counter + 1);
			break;
		}
	}
	pRecv->Window_Border = Window_Border;

	if (pRT->Alive_Timer > 0)
	{
		if (Packet_Recved)
			pRT->Alive_Timer = ALIVE_KEEP;
		else if (pRT->Alive_Timer > Time_Passed)
			pRT->Alive_Timer -= Time_Passed;
		else /*连接监控计时器超时, 设置连接失效*/
		{
			pRT->Connection_Status = CONNECTION_DOWN;
			pRT->RTO = RTO_MAX >> 2;
			pRT->RTO_Timer = pRT->Host_Flag ? 0 : 1;
			pRT->RTTs = -1;
			pRT->Alive_Timer = 0, pRT->Alive_Refresh_Timer = 0; /*禁止连接监控计时器和保活计时器*/
			pRT->ssthresh = (pRT->CWnd > 4) ? (pRT->CWnd >> 1) : 2;
			pRT->CWnd = 1;
		}
	}
#undef ADJUST_RECEIVE_WINDOW
}
/* END of RT_Recv_Packet */


/*.BH-------------------------------------------------------------
**
** 函数名: RT_Protocol_Process
**
** 描述: RT协议主处理接口函数
**
** 输入参数:
**          Handler                : void * const, RT句柄
**          Message_Process_Func() : int *, 上层消息处理函数指针(可以为NULL)
**          Message_Process_Handler: void * const, Message_Process_Func()调用的处理句柄
**
** 输出参数:
**          返回值: int, > 0, 连接有效
**                         0, 连接无效
**                        -1, 句柄无效
**
** 设计注记:
**          周期调用，调用周期视具体应用场景而定，建议为50ms
**          当Message_Process_Func()有效时, 可使应用直接在RT协议的缓存中调用(*Message_Process_Func)()处理消息, 减少调用RT_Recv()进行消息复制的开销
**            (*Message_Process_Func)()返回值小于0时,表示此次处理未成功,上层要求SCP继续保留该数据缓存单元,留待下次调用时再处理
**.EH-------------------------------------------------------------
*/
static int RT_Protocol_Process(void * const Handler,
			int (*Message_Process_Func)(void * const Handler, unsigned char * const Message, int const LenBytes), void * const Message_Process_Handler)
{
	RT_INNER_TYPE *pRT = (RT_INNER_TYPE*)Handler;
	unsigned int Last_Time;
#if SCP_RUNTIME_ENVIRONMENT == 2
	long long SystemTime_ns;
#endif

	if (Handler == NULL)
		return -1;
	Last_Time = pRT->SystemClock;
	Timer_Refresh(pRT->SystemClock);
	RT_Recv_Packet(pRT, pRT->SystemClock - Last_Time);
	if (Message_Process_Func)
		RT_Process_Message(pRT, Message_Process_Func, Message_Process_Handler);
	RT_Send_Packet(pRT, pRT->SystemClock - Last_Time);
	return (pRT->Connection_Status == CONNECTION_ACTIVE);
}
/* END of RT_Protocol_Process */


/*.BH-------------------------------------------------------------
**
** 函数名: SCP_Protocol_Init
**
** 描述: RT(Reliable Transfer, 可靠传输)协议精简版初始化接口函数
**
** 输入参数:
**          Handler          : SCP_STRUCT_TYPE * const, 需初始化的SCP句柄
**          Host_Flag        : int const, 主从标志, 0-从机Terminal 其余-主机Host
**          Packet_Buffer_Sum: int const, 发送/接收分组缓存单元数量(可缓存的分组个数),根据设计此值不可小于128,建议256以上
**          Send_Msg_MaxBytes: int const, 发送最大消息长度, 根据设计此值不可大于65528
**          Recv_Msg_MaxBytes: int const, 接收最大消息长度, 根据设计此值不可大于65528
**          MultiTask_Mode   : int const, 多任务支持标志, 多任务调用RT_Send()时为1, 其他情况为0
**          IO_Handler       : void * const, 链路层IO句柄
**
** 输出参数:
**          返回值: int, >= 0, 初始化成功
**                         -1, 初始化失败(句柄无效)
**                         -2, 初始化失败(无效参数)
**                         -3, 申请相关内存空间失败
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
int SCP_Protocol_Init(SCP_STRUCT_TYPE * const Handler, int const Host_Flag, int const Packet_Buffer_Sum, int const Send_Msg_MaxBytes, int const Recv_Msg_MaxBytes, int const MultiTask_Mode, void * const IO_Handler)
{
	RT_INNER_TYPE *pRT = (RT_INNER_TYPE*)Handler;
	SEND_STRUCT_TYPE *pSend;
	RECV_STRUCT_TYPE *pRecv;
	int i;
	char *Base;

	if (pRT == NULL)
		return -1;
	if ((Packet_Buffer_Sum < WINDOW_WIDTH) || (Send_Msg_MaxBytes < 1) || (Send_Msg_MaxBytes > 65528) || (Recv_Msg_MaxBytes < 1) || (Recv_Msg_MaxBytes > 65528))
		return -2;
	pSend = &pRT->SendData;
	pSend->PktBuf_Sum = Packet_Buffer_Sum;
	if (MemPool_Create(&pSend->PktBuf_MemPool, pSend->PktBuf_Sum, ((Send_Msg_MaxBytes + 13) + 3) / 4, MultiTask_Mode) < 0) /*+13适配(分组4+数据报4+帧5), +3/4凑整32位字*/
		return -3;
	Base = (char*)malloc(2 * (pSend->PktBuf_Sum + 1) * sizeof(char*));
	if (Base == NULL)
		return -3;

	pRecv = &pRT->RecvData;
	pRecv->Buffer_Unit_LenBytes = ((Recv_Msg_MaxBytes > WINDOW_WIDTH) ? Recv_Msg_MaxBytes : WINDOW_WIDTH) + 4; /*+4适配分组*/
	if (MemPool_Create(&pRecv->PktBuf_MemPool, Packet_Buffer_Sum, (pRecv->Buffer_Unit_LenBytes + 3) / 4, 0) < 0) /*+3/4凑整32位字*/
	{
	    free(Base);
		return -3;
	}
	pRecv->Default_Packet_Buffer = (unsigned char*)pRecv->PktBuf_MemPool.Alloc(&pRecv->PktBuf_MemPool);
	pRecv->Current_Packet_Buffer = (unsigned char*)pRecv->PktBuf_MemPool.Alloc(&pRecv->PktBuf_MemPool);

	/*接收数据初始化*/
	pRecv->pR_Q_Msg = pRecv->pW_Q_Msg = 0;
	pRecv->Window_Border = 0;
	for (i = 0; i < WINDOW_WIDTH; i++)
		pRecv->Packet_Buffer[i] = NULL;
	pRecv->Input_Error_Counter = pRecv->AckSum_Error_Counter = pRecv->MsgQue_Error_Counter = 0;

	/*发送数据初始化*/
	pSend->Max_Message_LenBytes = Send_Msg_MaxBytes;
	if (MultiTask_Mode)
		MUTEX_CREATE(pSend->Mutex_Packet); 
	else
		pSend->Mutex_Packet = 0;
	pSend->Queue_Urgent_I_ptr_PktBuf = (unsigned char**)(Base);
	pSend->pR_Q_UI_Pkt = pSend->pW_Q_UI_Pkt = 0;
	pSend->Queue_Normal_I_ptr_PktBuf = (unsigned char**)(Base + (pSend->PktBuf_Sum + 1) * sizeof(char*));
	pSend->pR_Q_NI_Pkt = pSend->pW_Q_NI_Pkt = 0;

	pSend->S_Packet_Buffer[8] = SUPERVISORY_PACKET;
	pSend->S_Packet_Buffer[9] = 0, pSend->S_Packet_Buffer[10] = 0, pSend->S_Packet_Buffer[11] = 0;
	pSend->S_Packet_Index = 0;
	for (i = 0; i < PACKET_SERIAL_RANGE; i++)
		pSend->Packet_Status[i] = SEND_STATUS_WAITING;
	pSend->pRead_I = 0, pSend->pWrite_I = 0;
	pRT->CWnd = 1, pRT->ssthresh = 16;
	pSend->ReSend_Error_Counter = pSend->SendBuf_Error_Counter = pSend->Output_Error_Counter = 0;

	pRT->Host_Flag = Host_Flag;
	pRT->IO_Handler = IO_Handler;
	pRT->Connection_Status = CONNECTION_INIT;
	pRT->Connection_Response = 0;

	pRT->RTO = RTO_MAX >> 2;
	pRT->RTO_Timer = Host_Flag ? 0 : 1;
	pRT->RTTs = -1;
	pRT->Alive_Timer = 0, pRT->Alive_Refresh_Timer = 0;
	pRT->SystemClock = 0;

	pRT->Send = RT_Send;
	pRT->Recv = RT_Recv;
	pRT->Send_Urgent = RT_Send_Urgent;
	pRT->Get_Fault_Sum = RT_Get_Fault_Sum;
	pRT->Protocol_Process = RT_Protocol_Process;
	return 0;
}
/* END of SCP_Protocol_Init */

#undef MUTEX_CREATE
#undef MUTEX_TAKE
#undef MUTEX_RELEASE
#undef MUTEX_TYPE
#undef NO_APEX_TIMER_SUPPORT
#undef Timer_Refresh
#undef PACKET_SERIAL_RANGE
#undef WINDOW_WIDTH
#undef SEND_STATUS_WAITING
#undef SEND_STATUS_SENDING
#undef SEND_STATUS_COUNTING
#undef SEND_STATUS_ACKED
#undef SEND_STATUS_RESENDING
#undef SEND_STATUS_RECOUNTING
#undef MAINTAIN_PACKET_CONNECTION_KEEPING
#undef MAINTAIN_PACKET_REQUEST_INITIAL
#undef MAINTAIN_PACKET_REQUEST_RESUME
#undef MAINTAIN_PACKET_RESPONSE_INITIAL
#undef MAINTAIN_PACKET_RESPONSE_RESUME
#undef SUPERVISORY_PACKET
#undef INFORMATION_PACKET
#undef CONNECTION_INIT
#undef CONNECTION_DOWN
#undef CONNECTION_WAIT
#undef CONNECTION_ACTIVE
#undef RTO_MAX
#undef RTO_MIN
#undef ALIVE_KEEP
#undef ALIVE_REFRESH
#undef SEND_STRUCT_TYPE
#undef RECV_STRUCT_TYPE
#undef RT_INNER_TYPE
#undef SCP_RUNTIME_ENVIRONMENT
#undef SCP_CALLING_DELTA_TIME
