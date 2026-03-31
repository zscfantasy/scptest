/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2020年
**
** 文件名:  SCP_Lite_Protocol.h
**
** 描述:    声明通过串行通信协议SCP(Serial Communication Protocol)精简版进行通讯所需要使用的宏定义和函数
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
**    精简版SCP作为传输层协议, 跳过网络层直接调用链路层, 适用于点对点通信场景
**    精简版SCP仅实现RT可靠传输, BED传输可由应用直接调用链路层协议实现
**-----------------------------------------------------------
*/
#ifndef _SCP_Lite_Protocol_h
#define _SCP_Lite_Protocol_h

/*---------------------------------
**         宏定义
**---------------------------------
*/
/*SCP运行环境, 用以选择信号量和时钟等实现途径*/
#define SCP_RUNTIME_ENVIRONMENT  0 /*vxWorks653/OSAC环境下定义为2, vxWorks5.x/6.x环境下定义为1, 其他环境下定义为0(无多任务保护)*/
#define SCP_CALLING_DELTA_TIME  50 /*RT协议主处理两次调用之间的时间差, 单位:ms, 可以是调用任务周期, 也可以是计时器差值计算方法, SCP_RUNTIME_ENVIRONMENT为0/1时有效*/

#define RT_HOST      1 /*RT连接主机*/
#define RT_TERMINAL  0 /*RT连接从机*/

#define RT_FAULT_RESEND   0 /*RT故障信息: 重发计数*/
#define RT_FAULT_SENDBUF  1 /*RT故障信息: 发送分组缓存申请失败计数*/
#define RT_FAULT_OUTPUT   2 /*RT故障信息: 发送输出接口错误计数*/
#define RT_FAULT_INPUT    3 /*RT故障信息: 接收输入接口错误计数*/
#define RT_FAULT_ACKSUM   4 /*RT故障信息: S分组响应I分组数量异常故障计数*/
#define RT_FAULT_MSGQUE   5 /*RT故障信息: 消息地址队列满故障计数*/

#define RT_S_PACKET_MAX_LEN  132 /*RT协议S分组最大长度*/


/*---------------------------------
**            类型定义
**---------------------------------
*/
typedef struct
{
	int (*Send)(void * const Handler, void * const Payload, int const LenBytes);
	int (*Recv)(void * const Handler, void * const Buffer,  int const MaxBytes);

	int (*Send_Urgent)(void * const Handler, void * const Message, int const LenBytes);

	/*.BH-------------------------------------------------------------
	**
	** 函数名: Protocol_Process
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
	int (*Protocol_Process)(void * const Handler, int (*Message_Process_Func)(void * const Handler, unsigned char * const Message, int const LenBytes), void * const Message_Process_Handler);

	/*.BH-------------------------------------------------------------
	**
	** 函数名: Get_Fault_Sum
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
	int (*Get_Fault_Sum)(void * const Handler, unsigned int const Fault_Index);

	char RT_Data[3128];
} SCP_STRUCT_TYPE;


/*---------------------------------
**         函数声明
**---------------------------------
*/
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
extern int SCP_Protocol_Init(SCP_STRUCT_TYPE * const Handler, int const Host_Flag, int const Packet_Buffer_Sum, int const Send_Msg_MaxBytes, int const Recv_Msg_MaxBytes, int const MultiTask_Mode, void * const IO_Handler);

#endif
