#define PART_TM4C1294NCPDT 1

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "protocolo.h"
#include "filas.h"
#include "reles.h"

#define PINO_RELE0 GPIO_PIN_1 // PN1 = LED1
#define PINO_RELE1 GPIO_PIN_0 // PN0 = LED2
#define PINO_RELE2 GPIO_PIN_4 // PF4 = LED3

#define PINOS_PORTN (PINO_RELE0 | PINO_RELE1)
#define PINOS_PORTF (PINO_RELE2)

// Estado dos reles - bit 3 = rele 0, bit 2 = rele 1, bit 1 = rele 2
static uint8_t estadoReles;

static void Reles_Atualiza(void)
{
  uint8_t portN = 0;
  uint8_t portF = 0;

  // Rele 0 -> LED1 (PN1), Rele 1 -> LED2 (PN0)
  if (estadoReles & 0x08) portN |= PINO_RELE0;
  if (estadoReles & 0x04) portN |= PINO_RELE1;

  // Rele 2 -> LED3 (PF4)
  if (estadoReles & 0x02) portF |= PINO_RELE2;

  GPIOPinWrite(GPIO_PORTN_BASE, PINOS_PORTN, portN);
  GPIOPinWrite(GPIO_PORTF_BASE, PINOS_PORTF, portF);
}

void Reles_Init(void)
{
  estadoReles = 0;

  SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
  SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);

  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) { }
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION)) { }

  GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, PINOS_PORTN);
  GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, PINOS_PORTF);

  Reles_Atualiza();
}

void Rele_Liga(uint8_t numeroRele)
{
  if (numeroRele < NUM_RELES)
  {
    estadoReles |= (uint8_t)(0x08 >> numeroRele);
    Reles_Atualiza();
  }
}

void Rele_Desliga(uint8_t numeroRele)
{
  if (numeroRele < NUM_RELES)
  {
    estadoReles &= (uint8_t)~(0x08 >> numeroRele);
    Reles_Atualiza();
  }
}

void Rele_LigaTodos(void)
{
  estadoReles = 0x0E; // 1110
  Reles_Atualiza();
}

void Rele_DesligaTodos(void)
{
  estadoReles = 0x00;
  Reles_Atualiza();
}

void Reles_Aplica(uint8_t rele0, uint8_t rele1, uint8_t rele2)
{
  if (rele0) Rele_Liga(0); else Rele_Desliga(0);
  if (rele1) Rele_Liga(1); else Rele_Desliga(1);
  if (rele2) Rele_Liga(2); else Rele_Desliga(2);
}

uint8_t Rele_Status(void)
{
  return estadoReles;
}

void vTaskReles(void *pvParameters)
{
  ProtoMensagem mensagem;
  ProtoMensagem resposta;
  uint8_t status;

  (void)pvParameters;

  for (;;)
  {
    if (xQueueReceive(filaReles, &mensagem, portMAX_DELAY) == pdPASS)
    {
      if (mensagem.tipo != MSG_REQUISICAO)
      {
        continue;
      }

      // "RA": b03 = R0, b04 = R1, b05 = R2 (0 = OFF, 1 = ON)
      if (mensagem.comando == CMD_RELES)
      {
        Reles_Aplica(mensagem.dados[0], mensagem.dados[1], mensagem.dados[2]);
      }

      // Responde ao GateKeeper com o status dos reles ("RA" ou "SS")
      if ((mensagem.comando == CMD_RELES) || (mensagem.comando == CMD_STATUS))
      {
        status = Rele_Status();

        Protocolo_PreencheAleatorio(resposta.dados);
        resposta.dados[0] = (uint8_t)((status & 0x08) ? 1 : 0);
        resposta.dados[1] = (uint8_t)((status & 0x04) ? 1 : 0);
        resposta.dados[2] = (uint8_t)((status & 0x02) ? 1 : 0);

        resposta.tipo = MSG_RESPOSTA;
        resposta.comando = mensagem.comando;

        xQueueSend(filaReles, &resposta, portMAX_DELAY);

        // Avisa o GateKeeper de que a resposta ja esta na fila
        if (tarefaGateKeeper != NULL)
        {
          xTaskNotifyGive(tarefaGateKeeper);
        }
      }
    }
  }
}
