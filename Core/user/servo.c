#include "servo.h"
#define SERVO_MAX 125
#define SERVO_MIN 25
#define ARR 999

void set_servo(uint8_t angle)
{
	//оч╥Ы
	if(angle>180)	angle=180;
    uint8_t ccr=125-((angle)/180.0f*(SERVO_MAX-SERVO_MIN));
    __HAL_TIM_SetCompare(&htim1,TIM_CHANNEL_1,ccr);
}
