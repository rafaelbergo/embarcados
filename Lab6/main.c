#define PART_TM4C1294NCPDT 1

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "uart.h"
#include "reles.h"
#include "pwm.h"
#include "protocolo.h"
#include "console.h"
#include "gatekeeper.h"
#include "temperatura.h"
#include "filas.h"

uint32_t SystemCoreClock = 16000000;

// Filas de mensagens entre as tarefas
QueueHandle_t filaSensor1 = NULL;  // GateKeeper <-> Temperatura 
QueueHandle_t filaSensor2 = NULL;  // GateKeeper <-> PWM         
QueueHandle_t filaReles = NULL;    // GateKeeper <-> Reles

// Handle da tarefa GateKeeper, usado pelas tarefas para avisar a conclusao
TaskHandle_t tarefaGateKeeper = NULL;

#define PILHA_GATEKEEPER  384
#define PILHA_TAREFA      256

int main(void)
{
  BaseType_t retorno;
  SystemCoreClock = SysCtlClockFreqSet(SYSCTL_OSC_INT | SYSCTL_USE_PLL | SYSCTL_CFG_VCO_320, 40000000);

  UART0_Init(SystemCoreClock);
  Reles_Init();
  Init_PWM_Brilho();
  Protocolo_Init();
  Console_Inicio();

  filaSensor1 = xQueueCreate(2, sizeof(ProtoMensagem));
  filaSensor2 = xQueueCreate(2, sizeof(ProtoMensagem));
  filaReles = xQueueCreate(2, sizeof(ProtoMensagem));

  if ((filaSensor1 == NULL) || (filaSensor2 == NULL) || (filaReles == NULL))
  {
    while (1) { }
  }

  retorno = xTaskCreate(vTaskGateKeeper, "GateKeeper", PILHA_GATEKEEPER, NULL, 3, &tarefaGateKeeper);
  if (retorno == pdFAIL)
  {
    while (1) { }
  }

  retorno = xTaskCreate(vTaskTemperatura, "Temperatura", PILHA_TAREFA, NULL, 2, NULL);
  if (retorno == pdFAIL)
  {
    while (1) { }
  }

  retorno = xTaskCreate(vTaskPwm, "PWM", PILHA_TAREFA, NULL, 2, NULL);
  if (retorno == pdFAIL)
  {
    while (1) { }
  }

  retorno = xTaskCreate(vTaskReles, "Reles", PILHA_TAREFA, NULL, 2, NULL);
  if (retorno == pdFAIL)
  {
    while (1) { }
  }

  vTaskStartScheduler();

  while (1) { }
}
