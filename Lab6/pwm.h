#ifndef PWM_H
#define PWM_H

#include <stdint.h>

#define BRILHO_MAX 100

void Init_PWM_Brilho(void);
void Set_PWM_Brilho(uint16_t brilho);
uint16_t Get_PWM_Brilho(void);
void vTaskPwm(void *pvParameters);

#endif
