#ifndef RELES_H
#define RELES_H

#include <stdint.h>

#define NUM_RELES 3

void Reles_Init(void);
void Rele_Liga(uint8_t numeroRele);
void Rele_Desliga(uint8_t numeroRele);
void Rele_LigaTodos(void);
void Rele_DesligaTodos(void);
void Reles_Aplica(uint8_t rele0, uint8_t rele1, uint8_t rele2);
uint8_t Rele_Status(void);
void vTaskReles(void *pvParameters);

#endif
