#ifndef I2C_H
#define I2C_H

#include <stdint.h>

void I2C_Init(void);
int I2C_Read_Temperature(float *temperature);
int I2C_Read_Humidity(float *humidity);

#endif // I2C_H
