#define PART_TM4C1294NCPDT 1

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/pwm.h"
#include "driverlib/sysctl.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "protocolo.h"
#include "filas.h"
#include "pwm.h"

// 40 MHz / 40000 = 1 kHz de frequencia de PWM
#define PERIODO_PWM 40000

static uint16_t brilhoAtual;

void Init_PWM_Brilho(void)
{
  SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
  SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM0);

  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) { }
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM0)) { }

  GPIOPinConfigure(GPIO_PF0_M0PWM0);
  GPIOPinTypePWM(GPIO_PORTF_BASE, GPIO_PIN_0);

  PWMClockSet(PWM0_BASE, PWM_SYSCLK_DIV_1);
  PWMGenConfigure(PWM0_BASE, PWM_GEN_0, PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
  PWMGenPeriodSet(PWM0_BASE, PWM_GEN_0, PERIODO_PWM);
  PWMPulseWidthSet(PWM0_BASE, PWM_OUT_0, 0);
  PWMGenEnable(PWM0_BASE, PWM_GEN_0);

  brilhoAtual = 0;
  Set_PWM_Brilho(0);
}

void Set_PWM_Brilho(uint16_t brilho)
{
  uint32_t largura;

  if (brilho > BRILHO_MAX)
  {
    brilho = BRILHO_MAX;
  }

  brilhoAtual = brilho;

  if (brilho == 0)
  {
    // Desliga a saida para apagar o LED
    PWMPulseWidthSet(PWM0_BASE, PWM_OUT_0, 0);
    PWMOutputState(PWM0_BASE, PWM_OUT_0_BIT, false);
    return;
  }

  largura = (PERIODO_PWM / 100) * brilho;

  if (largura >= PERIODO_PWM)
  {
    largura = PERIODO_PWM - 1;
  }

  PWMPulseWidthSet(PWM0_BASE, PWM_OUT_0, largura);
  PWMOutputState(PWM0_BASE, PWM_OUT_0_BIT, true);
}

uint16_t Get_PWM_Brilho(void)
{
  return brilhoAtual;
}

void vTaskPwm(void *pvParameters)
{
  ProtoMensagem mensagem;
  ProtoMensagem resposta;
  usuint16_2byte valor;

  (void)pvParameters;

  for (;;)
  {
    if (xQueueReceive(filaSensor2, &mensagem, portMAX_DELAY) == pdPASS)
    {
      if (mensagem.tipo != MSG_REQUISICAO)
      {
        continue;
      }

      if (mensagem.comando == CMD_PWM)
      {
        valor.B[0] = mensagem.dados[0];
        valor.B[1] = mensagem.dados[1];

        Set_PWM_Brilho(valor.I);
      }

      if ((mensagem.comando == CMD_PWM) || (mensagem.comando == CMD_STATUS))
      {
        valor.I = Get_PWM_Brilho();

        Protocolo_PreencheAleatorio(resposta.dados);
        resposta.dados[0] = valor.B[0];
        resposta.dados[1] = valor.B[1];

        resposta.tipo = MSG_RESPOSTA;
        resposta.comando = mensagem.comando;

        xQueueSend(filaSensor2, &resposta, portMAX_DELAY);

        if (tarefaGateKeeper != NULL)
        {
          xTaskNotifyGive(tarefaGateKeeper);
        }
      }
    }
  }
}
