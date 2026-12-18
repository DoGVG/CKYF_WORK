#ifndef W25Q64_H
#define W25Q64_H
#include <stdint.h>
void w25q_save(uint8_t* pData,uint16_t sz);
void w25q_read(uint8_t* pData,uint16_t sz);


#endif