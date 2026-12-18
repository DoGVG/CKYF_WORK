#include "usart_ts.h"
#include "gpio.h"
#include "w25q64.h"

#define BUF_SZ 128
#define key_low HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0)==GPIO_PIN_RESET
#define led_on  HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_SET)
#define led_off  HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET)
static uint8_t buf[BUF_SZ];//环形缓冲区
static volatile uint16_t idx_write,idx_read;//中断写，主循环读
static volatile uint8_t q_state;
static uint8_t buf_w25q[256];
//**********数据帧说明******************8
//帧头，功能码，长度，(数据)
#define HEAD 0x5a
#define DATA_TX 0x01
#define DATA_RX 0x02

static uint16_t get_lenth(void)
{
	return  (idx_write >= idx_read) ? (uint16_t)(idx_write - idx_read) : 0;
}
/*
*只读，不会移动下标,参数为偏移
*/
static uint8_t read_only(uint16_t idx)
{
	return (buf[(idx_read+idx)&(BUF_SZ-1)]);
}

/*
*下标后移n
*/
static void move_idx_read(uint16_t n)
{
	idx_read+=n;
}


//**********************接口***************************
 void usart_ts_put(uint8_t rx)
 {
	 
	 //检查缓冲区大小，满了丢弃新数据
	 if(get_lenth()>=BUF_SZ)//ps:读写指针使用单调递增的uint16_t>>bufsz,通过位运算实现取模，无符号回绕特性，减少了复杂特判
		 return ;
	 buf[(idx_write)&(BUF_SZ-1)]=rx;
	 idx_write=(uint16_t)(idx_write+1u);
 }
//task2
void task2_proc(void)
{
		if(get_lenth()<3)		return;
	while(get_lenth()>2)
	{
		static uint8_t data_len=0;
		//找帧头
		if(read_only(0)!=HEAD)
		{
			move_idx_read(1);
			continue;
		}
		switch (read_only(1))
		{
			case DATA_TX:
				data_len=read_only(2);
			if (get_lenth() < (uint16_t)(data_len + 3)) return;//数据收齐保护
				for (uint8_t i = 0; i < data_len; i++)
				{
					buf_w25q[i] = read_only(3 + i);
		
				}
				w25q_save(buf_w25q,data_len);
				move_idx_read(data_len+3);
			break;
			case DATA_RX:
				data_len=read_only(2);
			
				w25q_read(buf_w25q,data_len);
				HAL_UART_Transmit(&huart1,buf_w25q,data_len,20);
				move_idx_read(3);
				break;
			default:
				break;
		}

	}



}

