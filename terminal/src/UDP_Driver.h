/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  UDP_Driver.h
**
** 描述:    声明了UDP通信所开放的所有接口
**
** 设计注记:
**
** 作者:
**     王念伟, 2017年1月开始编写本文件
**
** 更改历史:
**    2017年1月3日  创建本文件
**    $Revision$
**    $Date$
**    $Author$
**    $Log$
**
**-----------------------------------------------------------
*/
#ifndef __UDP_Driver__
#define __UDP_Driver__

/*---------------------------------
**            宏定义
**---------------------------------
*/
/*UDP接收模式*/
#define UDP_RECV_BLOCK   0 /*阻塞式接收*/
#define UDP_RECV_NONBLK  1 /*非阻塞式接收*/


/*---------------------------------
**            类型定义
**---------------------------------
*/
typedef struct
{
	int (*Send)(void * const Handler, void * const Payload, int const LenBytes);
	int (*Recv)(void * const Handler, void * const Buffer,  int const MaxBytes);

	char UDP_Data[72];
} UDP_STRUCT_TYPE;


/*---------------------------------
**         函数声明
**---------------------------------
*/

extern int UDP_Select(UDP_STRUCT_TYPE * const Handler, int Number);
/*.BH-------------------------------------------------------------
**
 ** 函数名: UDP_Init
**
** 描述: UDP初始化接口函数
**
** 输入参数:
**          Handler        : UDP_STRUCT_TYPE * const, 需初始化的UDP句柄
**          Peer_IP        : unsigned int const, 对方设备IP地址
**          Peer_Port 	   : unsigned short const, 对方设备UDP端口号
**          Self_IP        : unsigned int const, 本方设备IP地址(单网卡环境可置零,多网卡环境必须指定通信网卡地址)
**          Self_Port      : unsigned short const, 本方设备UDP端口号
**          Recv_Cache     : int const, 接收缓存大小(系统默认为8192, 大数据量时可增加)
**          Recv_Block_Mode: int const, 接收模式: 0-阻塞, 1-非阻塞
**
** 输出参数:
**          返回值: int, >= 0, 初始化成功
**                     -1, 初始化失败(无效参数)
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
extern int UDP_Init(UDP_STRUCT_TYPE * const Handler, unsigned int const Peer_IP, unsigned short const Peer_Port,
		unsigned int const Self_IP, unsigned short const Self_Port,  int const Recv_Cache, int const Recv_Block_Mode);

#endif
