#include "can.h"
#include "main.h"
#include "bsp_can.h"
#include <stdint.h>
uint32_t mailbox;
/*
*初始化，启动can
*/
void can_init(void)
{
	CAN_FilterTypeDef f;
	f.FilterBank           = 0;   
	f.FilterMode           = CAN_FILTERMODE_IDMASK;
	f.FilterScale          = CAN_FILTERSCALE_32BIT;
	f.FilterIdHigh         = (0x114)<<5;
	f.FilterIdLow          = 0x0000;
	f.FilterMaskIdHigh     = (0x7fe)<<5;
	f.FilterMaskIdLow      = 0x0000;
	f.FilterFIFOAssignment = CAN_RX_FIFO0;
	f.FilterActivation     = ENABLE;
	f.SlaveStartFilterBank = 14;
	HAL_CAN_ConfigFilter(&hcan1,&f);
	HAL_CAN_Start(&hcan1);
	HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);

}

/*
0->成功
1->数据过长
2->无空邮箱
*/

uint8_t can_send(uint8_t* pData,uint32_t to_stdid,uint8_t len)
{
	if(len>8)	return 1;
	//帧头准备
	CAN_TxHeaderTypeDef tx={0};
	tx.StdId=to_stdid;
	tx.DLC=len;
	tx.ExtId=0;
	tx.IDE=CAN_ID_STD;
	tx.RTR=CAN_RTR_DATA;
	tx.TransmitGlobalTime=DISABLE;
	//
	if (HAL_CAN_AddTxMessage(&hcan1, &tx,pData, &mailbox) != HAL_OK)
	{
		return 2;
	}
	return 0;
}

