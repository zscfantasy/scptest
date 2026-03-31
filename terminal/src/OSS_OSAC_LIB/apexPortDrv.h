/*-----------------------------------------------------------------------------------------
**
** 版权（Copyright）    : 中国航空无线电电子研究所, 2017
**
** 文件名（File Name）  : apexPortDrv.h
**
** 描述（Description）  : Apex 端口驱动头文件
**
** 作者 (Author)        : Peng Yong Chao
**
** 更改历史（Modification History）:
**          
**           
** $Log:
**
**---------------------------------------------------------------------------------------
*/
#ifndef __INCapexPortDrvh
#define __INCapexPortDrvh

#ifdef __cplusplus
extern "C" {
#endif

#include <configRecordLib.h>

/* defines */

/* extern */

/* typedefs */

typedef APEX_INTEGER PORT_ID;

typedef struct port_info   /* port information for GET_QUEUING_PORT_STATUS */
    {
    int type;   /* Type of port (PORT_MODE_TYPE : QUEUING or SAMPLING) */
    union
        {
            struct 
            {
            int nbMsgStored; /* Number of message stored into coreOs port */
            int nbMsgUnused; /* Number of free message into coreOs port   */
            } queuing;

            struct
            {
            INT64 date;      /* the date of last valid message, else 0    */
	    int empty;       /* empty indicator                           */
            } sampling;
        } u;
    } PORT_INFO;

typedef STATUS (*PORT_FUNCPTR_ATTACH)(
    char * 		name,
    PORT_ID		portId,
    PORT_CFG_RECORD * 	pCfg,
    int *		pPseudoPortId,
    PORT_MODE_TYPE      mode
    );

typedef int (*PORT_FUNCPTR_READ)(
    int			pPseudoPortId,
    PORT_CFG_RECORD * 	pCfg,
    PORT_MODE_TYPE      mode,
    PORT_MSG * 		pOsMsg,
    char * 		pUserBuffer,
    SAP_ADDRESS_TYPE * 	pSrcUserHeader,
    SAP_ADDRESS_TYPE * 	pDstUserHeader,
    UINT64		remainingTime,
    BOOL * 		canAcceptMore,
    int * 		copyStatus,
    BOOL *              overflow      /* return TRUE if overflow has occured */
    );

typedef int (*PORT_FUNCPTR_WRITE)(
    int			pPseudoPortId,
    PORT_CFG_RECORD * 	pCfg,
    PORT_MODE_TYPE      mode,
    PORT_MSG * 		pOsMsg,
    UINT64		remainingTime,
    BOOL * 		canAcceptMore,
    char *              channelBuf,
    int * 		copyStatus
    );

typedef BOOL (*PORT_FUNCPTR_AVAILABLE)(
    int			pPseudoPortId,
    PORT_DIRECTION_TYPE	direction
    );

typedef STATUS (*PORT_FUNCPTR_STATUS)(
    int			pPseudoPortId,
    PORT_INFO *		pPortInfo
    );

typedef struct port_drv_fct	/* function pointers for pseudo port driver */
    {
    PORT_FUNCPTR_ATTACH		attachRtn;     /* called at port attach time */
    PORT_FUNCPTR_READ		readRtn;       /* read data from port */
    PORT_FUNCPTR_WRITE		writeRtn;      /* write data to port */
    PORT_FUNCPTR_AVAILABLE	availableRtn;  /* get port availablbility */
    PORT_FUNCPTR_STATUS		statusRtn;     /* get port status */
    } PORT_DRV_FCT;

/* function declarations */

extern STATUS portPseudoDrvAdd 
    (
    PORT_DRV_FCT *	pPortDrvFct,	/* pointer to driver functions */
    char *		name,		/* name of the pseudo driver */
    PORT_MODE_TYPE	mode 		/* type QUEUING or SAMPLING */
    );

#ifdef __cplusplus
}
#endif

#endif /* __INCapexPortDrvh */

