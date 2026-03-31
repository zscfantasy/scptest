/*-----------------------------------------------------------
**
** 版权:    中国航空无线电电子研究所, 2017年
**
** 文件名:  UDP_Driver.c
**
** 描述:    定义了通过UDP进行通信所需的所有函数和变量
**
** 定义的函数:
**    UDP_Init()
**    UDP_Send()
**    UDP_Recv()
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
/*UDP运行环境*/
#ifndef __unix
    #define __unix
#endif
#ifdef _WIN32
#define UDP_UNDER_VXWORKS   0
#else
/*Windows C++运行环境下定义为0, vxWorks5.x环境下定义为1, vxWorks6.x环境下定义为2, 天脉3环境下定义为3*/
#define UDP_UNDER_VXWORKS   2
#endif

#if UDP_UNDER_VXWORKS > 0
#if defined(ACORE) || defined(ACOREMP)
	#include <sysIO.h>
#endif
#if defined(VXWORKS)
	#include <ioLib.h>
    #include <sockLib.h>
#endif
	#include <netinet/in.h>
#if defined(SYLIXOS)
    #include <socket.h>
#endif

#if defined(__unix)
    #include <sys/socket.h>
    #include <sys/ioctl.h>
#endif
	#include <string.h>
	#include <stdio.h>
	#include <fcntl.h>
	#include <errno.h>
	#include "UDP_Driver.h"
#if UDP_UNDER_VXWORKS == 2
	typedef struct sockaddr SOCKADDR;
#endif
typedef int SOCKET;

#else
#include <WinSock2.h>
#include <stdio.h>
#pragma comment(lib, "WS2_32.lib")

#include "UDP_Driver.h"
typedef char* caddr_t;
static WSADATA wsaData;
#endif

typedef struct sockaddr_in SockAddr_TYPE;

typedef struct
{
	int (*Send)(void * const Handler, void * const Payload, int const LenBytes);
	int (*Recv)(void * const Handler, void * const Buffer,  int const MaxBytes);

	SOCKET		  Recv_Socket; /*接收和发送的socket*/
	SockAddr_TYPE Self_Address;/*配置接收IP与端口号，用于创建Recv_Socket*/
	SockAddr_TYPE Peer_Address;/*配置源端IP与端口号，用于判定接收数据来源*/
} UDP_INNER_TYPE;/*44字节*/

/*.BH-------------------------------------------------------------
**
** 函数名: UDP_Send
**
** 描述: UDP发送函数
**
** 输入参数:
**          Handler : void * const, UDP句柄
**          Payload : void * const, 发送数据指针
**          LenBytes: int const, 发送数据长度
**
** 输出参数:
**          返回值: int, >  0, 发送成功(返回发送数据长度, 单位:BYTE)
**                         -1, 句柄无效
**                         -2, Payload为空或LenBytes小于1
**                         -3, Socket故障
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
int UDP_Send(void * const Handler, void * const Payload, int const LenBytes)
{
	UDP_INNER_TYPE * pUDP = (UDP_INNER_TYPE*)Handler;
	int ret_val = 0;

	if (pUDP == NULL){
		ret_val = -1;
	}else if ((Payload == NULL) || (LenBytes < 1)){
		ret_val = -2;
	}else
	{
		ret_val = sendto(pUDP->Recv_Socket, (caddr_t)Payload, LenBytes, 0, (SOCKADDR*)&pUDP->Peer_Address, sizeof(SockAddr_TYPE));
#if UDP_UNDER_VXWORKS > 0
		if (ret_val == -1)
		{
			//printf(" UDP_Send Error %s\n", strerror(errno));
			ret_val = -3;
		}
#else
		if (ret_val == SOCKET_ERROR)
		{
			printf("UDP_Send errno = %d\n", WSAGetLastError());
			ret_val = -3;
		}
#endif

	}

	return ret_val;
}
/* END of UDP_Send */


/*.BH-------------------------------------------------------------
**
** 函数名: UDP_Recv
**
** 描述: UDP接收函数
**
** 输入参数:
**          Handler : void * const, UDP句柄
**          Buffer  : void * const, 存放接收数据的缓存指针
**          MaxBytes: int const, Buffer的最大容量
**
** 输出参数:
**          返回值: int, >= 1, 实际获取到的数据长度(单位:BYTE)
**                          0, 无数据可接收
**                         -1, 句柄无效
**                         -2, Buffer为空或MaxBytes长度不足
**                         -3, Socket故障
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
int UDP_Recv(void * const Handler, void * const Buffer, int const MaxBytes)
{
	UDP_INNER_TYPE * pUDP = (UDP_INNER_TYPE*)Handler;
	SockAddr_TYPE Source_Address;
	int Source_AddrSize = sizeof(SockAddr_TYPE);
	int ret_val = 0;

	if (pUDP == NULL){
		ret_val = -1;
	}else if ((Buffer == NULL) || (MaxBytes < 1)){
		ret_val = -2;
	}else
	{
		while ((ret_val = recvfrom(pUDP->Recv_Socket, (char*)Buffer, MaxBytes, 0, (SOCKADDR*)&Source_Address, &Source_AddrSize)) > 0)
		{
			if ((Source_Address.sin_addr.s_addr == pUDP->Peer_Address.sin_addr.s_addr) /*&& (Source_Address.sin_port == pUDP->Peer_Address.sin_port)*/)
			{
				pUDP->Peer_Address.sin_port = Source_Address.sin_port;
				break;
			}
		}
		if (ret_val < 0){
			ret_val = -3;
		}
	}

	return ret_val;
}
/* END of UDP_Recv */

/*.BH-------------------------------------------------------------
**
 ** 函数名: UDP_Select
**
** 描述: UDP选择接口
**
** 输入参数:
**          Handler        : UDP_STRUCT_TYPE ** const,UDP句柄
**
** 输出参数:
**          返回值: int, >= 0, 初始化成功
**                         -1, 初始化失败(句柄无效)
**
** 设计注记:
**
**.EH-------------------------------------------------------------
*/
int UDP_Select(UDP_STRUCT_TYPE * const Handler, int Number)
{
	UDP_INNER_TYPE *pUDP = NULL;
	struct timeval time_val;
	fd_set rset;
	int index;
	int Ret;

	if((Number <= 0) || (Handler == NULL)){
		return -1;
	}
	FD_ZERO(&rset);
	for(index = 0; index < Number; index++)
	{
		pUDP = (UDP_INNER_TYPE *)&Handler[index];
		FD_SET(pUDP->Recv_Socket, &rset);
	}

	time_val.tv_sec = 0;/*秒*/
	time_val.tv_usec = 0; /*微秒*/

	Ret = select(pUDP->Recv_Socket + 1, &rset, NULL, NULL, &time_val);
	switch(Ret)  /*需要确认是有数据就返回，还是要无论有无数据都要等到超时才返回*/
	{
	case -1: /*socket 没有超时，select异常*/
		printf("udp select errno 0x%x\n",errno);
		break;
	case  0: /*socket 超时*/
		break;
	default: /*socket 有数据*/
		break;
	}
	return Ret;
}

/*.BH-------------------------------------------------------------
**
 ** 函数名: UDP_Init
**
** 描述: UDP初始化接口函数
**
** 输入参数:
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
int UDP_Init(UDP_STRUCT_TYPE * const Handler, unsigned int const Peer_IP, unsigned short const Peer_Port,
			unsigned int const Self_IP, unsigned short const Self_Port,  int const Recv_Cache, int const Recv_Block_Mode)
{
	UDP_INNER_TYPE *pUDP = (UDP_INNER_TYPE*)Handler;
	unsigned int Recv_Mode;

#if UDP_UNDER_VXWORKS == 0
	static int First_Init = 1;
	if (First_Init)
		WSAStartup(MAKEWORD(2, 2), &wsaData);
	First_Init = 0;
#endif

	if (pUDP == NULL){
		return -1;
	}
	/*send buffer默认100000*/
//	if(0 == getsockopt(pUDP->Send_Socket, SOL_SOCKET, SO_SNDBUF, buffer, &Send_Cache))
//		printf("udp send buff size %d\n", *(int*)buffer);
	
	pUDP->Self_Address.sin_family = AF_INET;
	pUDP->Self_Address.sin_addr.s_addr = htonl(Self_IP);
	pUDP->Self_Address.sin_port = htons(Self_Port);
	pUDP->Recv_Socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (bind(pUDP->Recv_Socket, (SOCKADDR*)&(pUDP->Self_Address), sizeof(SockAddr_TYPE)) < 0)
	{
		return -1;
	}
	
	printf("[UDP_Init] socket number %d\n", pUDP->Recv_Socket);
	if (Recv_Cache > 8192){
		setsockopt(pUDP->Recv_Socket, SOL_SOCKET, SO_RCVBUF, (char*)&Recv_Cache, sizeof(int));
		setsockopt(pUDP->Recv_Socket, SOL_SOCKET, SO_SNDBUF, (char*)&Recv_Cache, sizeof(int));
	}
	
	Recv_Mode = (Recv_Block_Mode > 0);
#if UDP_UNDER_VXWORKS > 0
	ioctl(pUDP->Recv_Socket, FIONBIO, &Recv_Mode);
#else
	ioctlsocket(pUDP->Recv_Socket, FIONBIO, (u_long*)&Recv_Mode);
#endif

	pUDP->Peer_Address.sin_family = AF_INET;
	pUDP->Peer_Address.sin_addr.s_addr = htonl(Peer_IP);
	pUDP->Peer_Address.sin_port = htons(Peer_Port);

	pUDP->Send = UDP_Send;
	pUDP->Recv = UDP_Recv;

	return 0;
}
/* END of UDP_Init */

#undef UDP_UNDER_VXWORKS
