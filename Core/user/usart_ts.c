#include "usart_ts.h"
#include <string.h>
#include "CRCs.h"
#include "servo.h"
#include "gpio.h"
#include "usbd_cdc_if.h"
#define BUF_SZ 128
#define USB_CDC 1
#define key_low HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0)==GPIO_PIN_RESET
#define led_on  HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_SET)
#define led_off  HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET)
static uint8_t buf[BUF_SZ];//环形缓冲区
static volatile uint16_t idx_write,idx_read;//中断写，主循环读
//task2
static char s1[33];
static char s2[33];
static uint8_t s1_full;
static uint8_t dp[33][33];
static char dp_out[33];
//task3
//开大一点，防呆
static char s3[33];
typedef enum
{
	Q_IDLE=0,Q_DOWN,Q_LIGHT
}Q_STATE_T;

static volatile uint8_t q_state;


static uint8_t get_lenth(void)
{
	return idx_write-idx_read;
}
/*
*只读，不会移动下标,参数为偏移
*/
static uint8_t read_only(uint16_t idx)
{
	return (buf[(idx_read+idx)&(BUF_SZ-1)]);
}

/*
*下标后一n
*/
static void move_idx_read(uint16_t n)
{
	idx_read+=n;
}
/*
*数据发送，使用宏切换，0->usart,1->usbcdc
*/
static void my_transmit(uint8_t* buf,uint16_t sz)
{
	#if USB_CDC
	CDC_Transmit_FS(buf,sz);
	#else
	HAL_UART_Transmit(&huart1,buf,sz,20);
	
	
	
	#endif
		
}
/*
task2的每行字符获取,放在put数组,获取完毕返回1
*/
static uint8_t line_get(char* put)
{
	uint8_t sz=get_lenth();
	//遍历直到读到一个\n,从\n分割
	for(uint8_t i=0;i<sz;i++)
	{
		if(read_only(i)=='\n')
		{
			//再次从头开始遍历到i，记录下字符串
			uint8_t idx_set=0;
			for(int j=0;j<i;j++)
			{
				
				//vofa发存在送以\r\n结格式，尾为了防呆，要考虑排除\r
				if(read_only(j)=='\r')		continue;
				//按题意对大于32字符的限制
				if(idx_set>32)	break;
				put[idx_set++]=read_only(j);
			}
			//获取完毕，移动读下标，返回1
			move_idx_read(i+1);//i指向\n,移动到\n后一个
			put[idx_set]='\0';
			return 1;
		}
	}
	//没有读到\n,返回0
	return 0;
}

/*
*dp算出最长公共字串，cpy到dp_out
*/
static void dp_calculate(void)
{
	uint8_t l1=strlen(s1);
	uint8_t l2=strlen(s2);
	uint8_t best_len=0;
	//dp表示i,j结尾的字符串，所以存结尾(存l1)
	uint8_t best_idx=0;
	//边界处理&&初始化(多开一行一列，方便计算字符串开头的dp)
	for(uint8_t i=0;i<33;i++)
	{
		dp[i][0]=0;
		dp[0][i]=0;
	}
	//多开一行一列，所以dp索引对应了真实的元素位置
	for(uint8_t i=1;i<=l1;i++)
	{
		for(uint8_t j=1;j<=l2;j++)
		{
			if(s1[i-1]==s2[j-1])
			{
				dp[i][j]=dp[i-1][j-1]+1;
			}
			else
			{
				dp[i][j]=0;
			}
			if(dp[i][j]>best_len)
			{
				best_len=dp[i][j];
				best_idx=i;
			}
		
		}
	}
	//输出
	if(best_len==0)
	{
		strcpy(dp_out,"ROLLWOOD");
	}
	else
	{
		memcpy(dp_out,s1+best_idx-best_len,best_len);
		dp_out[best_len]='\0';
	}
	my_transmit((uint8_t*)dp_out,strlen(dp_out));
	my_transmit((uint8_t*)"\n",1);
	
}
/*
*transmit函数只能发uint8_t,反应时间仍有可能大于255ms,所以将时间转换为字符串再发送
*/
static void sendtime(uint32_t time)
{
	//固定发提示句
	my_transmit((uint8_t*)"your time is: ",14);
	
	static char time_tx_buf[20];
	//2进制转10进制存字符串
	sprintf(time_tx_buf,"%d",time);
	//usb异步发送，所以给他20ms发送时间
	HAL_Delay(20);
	my_transmit((uint8_t*)time_tx_buf,strlen(time_tx_buf));
}
//*************子任务切片******************8
static void task2_poll(void)
{
	char put[33]={0};
	//两行，所以用while直接处理两次
	while(line_get(put))
	{
		if(!s1_full)
		{
			strcpy(s1,put);
			s1_full=1;		
		}
		else
		{
			strcpy(s2,put);
			s1_full=0;
			//执行计算
			dp_calculate();
			
			
		}
	
	}

}
static void task1_poll(void)
{
	//缓冲区长度检验
	if(get_lenth()<3)	return;
	//readonly找帧头
	while(get_lenth()>=3)
	{
		//不是帧头，后移
		if(read_only(0)!=0xa5)
		{
			move_idx_read(1);
			continue;
			
		}
		//读到帧头，记录角度，校验ccr
		uint8_t angle=read_only(1);
		if(CRC08_Verify(&buf[idx_read],3))
		{
			set_servo(angle);
			//回显角度
			if(angle<=180)	my_transmit(&angle,1);
			else
			{
				angle=180;
				my_transmit(&angle,1);
			}
		}
		//crc不通过，发一句提示
		else	my_transmit((uint8_t*)"CRC_VERIFT ERRO\n",16);
		
		//完成所有逻辑，最后移动读指针
		move_idx_read(3);
	}
	
}

static void task3_poll(void)
{
	static uint32_t delay_time=0;
	static uint32_t ready_time=0;
	static uint32_t light_time=0;
	if(get_lenth()>=6)
	{//空闲才生成时间，点灯等操作，不空闲直接进状态机
	line_get(s3);
	
	if((strcmp(s3,"START")==0)&&q_state==Q_IDLE)
	{
		my_transmit((uint8_t*)"READY\n",6);
		delay_time=HAL_GetTick()%2001+1000;
		ready_time=HAL_GetTick();
		q_state=Q_DOWN;
	}
}
	//状态机,分灯亮灯灭两种状态，分别处理两种状态对应时的按下按钮
	switch(q_state)
	{
		case Q_DOWN:
			//判断该不该点灯
		if(HAL_GetTick()>=delay_time+ready_time)
		{
			led_on;
			light_time=HAL_GetTick();
			q_state=Q_LIGHT;
		}
		if(key_low)
		{
			my_transmit((uint8_t*)"EARLY\n",6);
			q_state=Q_IDLE;
		}
		break;
		case Q_LIGHT:
		if(key_low)
		{
			led_off;
			uint32_t qt=HAL_GetTick()-light_time;
			sendtime(qt);
			q_state=Q_IDLE;
		}
		break;
		default:
			break;
			
			
	}
}






//**************对外接口******************


/*
*搬运一个字节到缓冲区
*/
 void usart_ts_put(uint8_t rx)
 {
	 
	 //检查缓冲区大小，满了丢弃新数据
	 if(get_lenth()>=BUF_SZ)//ps:读写指针使用单调递增的uint16_t>>bufsz,通过位运算实现取模，无符号回绕特性，减少了复杂特判
		 return ;
	 buf[(idx_write)&(BUF_SZ-1)]=rx;
	 idx_write=(uint16_t)(idx_write+1u);
 }
 /*
 轮询完成任务，用宏切换
 */
 
 void usart_ts_poll(void)
 {
	 //task2_poll();
	 //tsk1_poll();
	 task3_poll();
 }
