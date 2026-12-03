#include <stdint.h>
#include <math.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "protocolo.h"
#include "filas.h"
#include "temperatura.h"

// Temperatura = (float)(Recebido * 7/3 * raiz(5))
float Temperatura_Calcula(float recebido)
{
  return (float)(recebido * (7.0f / 3.0f) * sqrtf(5.0f));
}

void vTaskTemperatura(void *pvParameters)
{
  ProtoMensagem mensagem;
  ProtoMensagem resposta;
  usfloat2byte entrada;
  usfloat2byte saida;

  (void)pvParameters;

  for (;;)
  {
    if (xQueueReceive(filaSensor1, &mensagem, portMAX_DELAY) == pdPASS)
    {
      if ((mensagem.tipo == MSG_REQUISICAO) && (mensagem.comando == CMD_TEMPERATURA))
      {
        entrada.B[0] = mensagem.dados[0];
        entrada.B[1] = mensagem.dados[1];
        entrada.B[2] = mensagem.dados[2];
        entrada.B[3] = mensagem.dados[3];
        saida.F = Temperatura_Calcula(entrada.F);

        Protocolo_PreencheAleatorio(resposta.dados);
        resposta.dados[0] = saida.B[0];
        resposta.dados[1] = saida.B[1];
        resposta.dados[2] = saida.B[2];
        resposta.dados[3] = saida.B[3];
        
        resposta.tipo = MSG_RESPOSTA;
        resposta.comando = mensagem.comando;

        xQueueSend(filaSensor1, &resposta, portMAX_DELAY);

        // Avisa o GateKeeper de que a resposta ja esta na fila
        if (tarefaGateKeeper != NULL)
        {
          xTaskNotifyGive(tarefaGateKeeper);
        }
      }
    }
  }
}
