#include "w25q64.h"
#include "main.h"
#include "spi.h"
#include "usart.h"
//本题数据全部写在0x000000开始的区域，每次都擦全扇区
//尝试了追加式但是地址处理绕晕了所以咕咕咕（（（（（（

#define SR1 0x05
#define W_EN 0x06
#define PAGE_PROG 0x02
#define READ 0x03

#define cs_low() HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET)
#define cs_high() HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET)

/*
*读sr1寄存器
*/
static uint8_t w25q_read_sr1()
{
	cs_low();
	uint8_t tx[2]={SR1};
	uint8_t rx[2]={0xff};
	HAL_SPI_TransmitReceive(&hspi1,tx,rx,2,20);
	cs_high();
	return rx[1];

}

/*
*擦除扇区区
*/
static void Secerase (void)
{
	
	//等待空闲
	while(w25q_read_sr1()&0x01);
	//使能
	cs_low();
	uint8_t tx=W_EN;
	HAL_SPI_Transmit(&hspi1,&tx,1,20);
	HAL_Delay(5);
	cs_high();
	//擦除
	cs_low();
	uint8_t buf[4]={0x20,0x00,0x00,0x00};
	HAL_SPI_Transmit(&hspi1,buf,4,20);
	cs_high();
	while(w25q_read_sr1()&0x01);
	
}
/*
*存数据
*/
void w25q_save(uint8_t* pData,uint16_t sz)
{
	uint8_t buf[4]={W_EN};
	//擦除
	Secerase();
	//使能
	cs_low();
	HAL_SPI_Transmit(&hspi1,buf,1,20);
		HAL_Delay(5);
	cs_high();
	//写入
	cs_low();
	buf[0]=PAGE_PROG;
	buf[1]=0x00;
	buf[2]=0x00;
	buf[3]=0x00;
	HAL_SPI_Transmit(&hspi1,buf,4,20);
	HAL_SPI_Transmit(&hspi1,pData,sz,20);
		cs_high();
	while(w25q_read_sr1()&0x01);

	
}
/*
*读数据
*/
void w25q_read(uint8_t* pData,uint16_t sz)
{
	uint8_t buf[4]={READ,0x00,0x00,0x00};
	cs_low();
	HAL_SPI_Transmit(&hspi1,buf,4,20);
	HAL_SPI_Receive(&hspi1,pData,sz,20);
	cs_high();
}