#include "lm75a.h"
#include "main.h"
#include "i2c.h"
#define LM75A_ADDR 0x90
#define TEMPMEM_ADDR 0x00
static uint8_t temp_buf[2];
static int16_t temp_raw;
static float temp;
/*
*拼接数据
*/
static inline void glue(int16_t* result, uint8_t* buf)
{
	*result=(int16_t)((int16_t)buf[0]<<8|buf[1]);
}
static void tp_read(void)
{
	HAL_I2C_Mem_Read(&hi2c2,LM75A_ADDR,TEMPMEM_ADDR,I2C_MEMADD_SIZE_8BIT,temp_buf,2,20);
	glue(&temp_raw,temp_buf);
	temp=(temp_raw>>5)*0.125;

}



//************接口*********************
void temp_update(void)
{
	tp_read();
}
float temp_get(void)
{
	return temp;
}