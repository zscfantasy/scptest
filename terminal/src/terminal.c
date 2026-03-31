#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "UDP_Driver.h"
#include "SCP_Lite_Protocol.h"
#include "./OSS_OSAC_LIB/apexTime.h"
#include "./OSS_OSAC_LIB/apexProcess.h"
#include "./OSS_OSAC_LIB/apexSemaphore.h"
#include "./OSS_OSAC_LIB/apexPartition.h"

#define MAIN_PROCESS_FREQUENCY		20
#define MAIN_PROCESS_PRIORITY		100
#define Time_1S		1000000000	/*单位:1ns*/
#define Time_1MS	1000000		/*单位:1ns*/

#define PERIOD_MS   1000
#define IP_TO_HEX(a, b, c, d) \
    ((((unsigned int)(a) & 0xFF) << 24) | \
     (((unsigned int)(b) & 0xFF) << 16) | \
     (((unsigned int)(c) & 0xFF) << 8) | \
     ((unsigned int)(d) & 0xFF))

SCP_STRUCT_TYPE SCP_Handler;
UDP_STRUCT_TYPE UDP_Handler;

extern int apex_lib_init(char* part_name);

int SCP_Process(void * const Handler, unsigned char * const Payload, int const LenBytes)
{
	int32_t i_Length = 0;
    //todo

	return i_Length;
}

void PSSS_Hand_Process(void)
{
	int32_t Ret;
    static int32_t Link_Status = 0;

    Ret = SCP_Handler.Protocol_Process(&SCP_Handler, SCP_Process, NULL);
    if(Link_Status != ((Ret > 0) ? 1 : 0))
    {
        Link_Status ^= 1;
        printf(Link_Status ? "SCP-DLR Online\n" : "SCP-DLR Offline\n");
    }
		
}

static void MainProcess(void)
{
	RETURN_CODE_TYPE retCode;
	SYSTEM_TIME_TYPE sys_Time = 0;
	
	while (1)
	{
		PERIODIC_WAIT(&retCode);

		PSSS_Hand_Process();
	}

}

static void Process_Create(void)
{
	/*任务列表*/
	static PROCESS_ATTRIBUTE_TYPE processTable[] =
	{
		{"Main_Process", MainProcess, 0x80000, MAIN_PROCESS_PRIORITY, Time_1S / MAIN_PROCESS_FREQUENCY, -1, SOFT},
	};
	PROCESS_ID_TYPE  processId;
	RETURN_CODE_TYPE retCode;
	int i;

	for (i = 0; i < sizeof(processTable) / sizeof(PROCESS_ATTRIBUTE_TYPE) ; i++)
	{
		CREATE_PROCESS(&(processTable[i]), &processId, &retCode);
		START(processId, &retCode);
	}
}
/* END of Process_Create */

int32_t main(int agrc, char* argv[]) 
{
	RETURN_CODE_TYPE retCode;
	int32_t i_Ret;
    uint32_t peerip = IP_TO_HEX(127,0,0,1);
    uint32_t selfip = IP_TO_HEX(127,0,0,1);
    char buffer[32];

	//OSS_APEX初始化
	apex_lib_init("TERMINAL");

	i_Ret = UDP_Init(&UDP_Handler, 
        peerip, 15002, selfip, 15001, 0, UDP_RECV_NONBLK);
    if(i_Ret < 0){
        printf("UDP 初始化失败\n");
        return -1;
    }

	//初始化SCP对象,CMD
	i_Ret = SCP_Protocol_Init(&SCP_Handler, 
        RT_TERMINAL, 128, 48 * 1024 + 1024, 128, 0, &UDP_Handler);
	if(i_Ret < 0){
        printf("SCP 初始化失败\n");
        return -1;
    }

   	//创建任务
	//Process_Create();
	//SET_PARTITION_MODE(NORMAL, &retCode);

	while (1)
	{
		TIMED_WAIT((long long)Time_1S/20, &retCode);
		PSSS_Hand_Process();
	}
	getchar();
	return 0;

}


