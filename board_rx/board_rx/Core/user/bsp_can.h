#ifndef BSP_CAN_H
#define BSP_CAN_H

#include <stdint.h>

void    can_init(void);
uint8_t can_send(uint8_t *pData, uint32_t to_stdid, uint8_t len);

#endif
