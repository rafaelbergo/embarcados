#define PART_TM4C1294NCPDT 1

#include <stdint.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "uart.h"
#include "protocolo.h"
#include "filas.h"
#include "console.h"
#include "gatekeeper.h"

// Tempo maximo de espera pela conclusao de uma tarefa (ms)
#define TEMPO_RESPOSTA_MS 500

static ConsoleEstado estado;

// Envia a requisicao para a tarefa e aguarda a mensagem de conclusao dela.
static uint8_t GateKeeper_Pergunta(QueueHandle_t fila, ProtoMensagem *requisicao, ProtoMensagem *resposta, const char *tarefa)
{
  xQueueReset(fila);
  (void)ulTaskNotifyTake(pdTRUE, 0);

  if (xQueueSend(fila, requisicao, pdMS_TO_TICKS(TEMPO_RESPOSTA_MS)) != pdPASS)
  {
    Console_TempoEsgotado(tarefa);
    return 0;
  }

  if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TEMPO_RESPOSTA_MS)) == 0)
  {
    Console_TempoEsgotado(tarefa);
    return 0;
  }

  if (xQueueReceive(fila, resposta, 0) != pdPASS)
  {
    return 0;
  }

  if (resposta->tipo != MSG_RESPOSTA)
  {
    return 0;
  }

  return 1;
}

// Processa um pacote valido vindo do PC
static void GateKeeper_Processa(const uint8_t *pacote)
{
  uint8_t pacoteResposta[PROTO_TAMANHO];
  uint8_t dados[PROTO_TAM_DADOS];
  ProtoMensagem requisicao;
  ProtoMensagem resposta;
  usfloat2byte temperatura;
  usuint16_2byte pwm;
  ComandoId comando;
  uint8_t i;

  comando = Protocolo_Comando(pacote);

  // Copia os dados recebidos (b03 - b10)
  memcpy(dados, &pacote[PROTO_POS_DADOS], PROTO_TAM_DADOS);

  requisicao.tipo = MSG_REQUISICAO;
  requisicao.comando = (uint8_t)comando;
  memcpy(requisicao.dados, dados, PROTO_TAM_DADOS);

  switch (comando)
  {
    // "PI" - PING: nao envolve tarefa, o proprio GateKeeper responde
    case CMD_PING:
      Protocolo_PreencheAleatorio(dados);
      break;

    // "TS" - envia o float recebido para a Tarefa 2 e recebe a temperatura
    case CMD_TEMPERATURA:
      temperatura.B[0] = dados[0];
      temperatura.B[1] = dados[1];
      temperatura.B[2] = dados[2];
      temperatura.B[3] = dados[3];
      estado.entrada = temperatura.F;

      if (GateKeeper_Pergunta(filaSensor1, &requisicao, &resposta, "Temperatura"))
      {
        memcpy(dados, resposta.dados, PROTO_TAM_DADOS);
      }
      else
      {
        // Sem resposta: devolve a ultima temperatura conhecida
        Protocolo_PreencheAleatorio(dados);
        temperatura.F = estado.temperatura;
        memcpy(dados, temperatura.B, 4);
      }

      temperatura.B[0] = dados[0];
      temperatura.B[1] = dados[1];
      temperatura.B[2] = dados[2];
      temperatura.B[3] = dados[3];
      estado.temperatura = temperatura.F;
      break;

    // "PS" - envia o brilho para a Tarefa 3 e recebe o status do PWM
    case CMD_PWM:
      if (GateKeeper_Pergunta(filaSensor2, &requisicao, &resposta, "PWM"))
      {
        memcpy(dados, resposta.dados, PROTO_TAM_DADOS);
      }
      else
      {
        Protocolo_PreencheAleatorio(dados);
        pwm.I = estado.pwm;
        dados[0] = pwm.B[0];
        dados[1] = pwm.B[1];
      }

      pwm.B[0] = dados[0];
      pwm.B[1] = dados[1];
      estado.pwm = pwm.I;
      break;

    // "RA" - envia os acionamentos para a Tarefa 4 e recebe o status
    case CMD_RELES:
      if (GateKeeper_Pergunta(filaReles, &requisicao, &resposta, "Reles"))
      {
        memcpy(dados, resposta.dados, PROTO_TAM_DADOS);
      }
      else
      {
        Protocolo_PreencheAleatorio(dados);
        dados[0] = estado.reles[0];
        dados[1] = estado.reles[1];
        dados[2] = estado.reles[2];
      }

      for (i = 0; i < 3; i++)
      {
        estado.reles[i] = (uint8_t)(dados[i] ? 1 : 0);
      }
      break;

    // "SS" - pede o status do PWM (Tarefa 3) e dos reles (Tarefa 4)
    case CMD_STATUS:
      requisicao.comando = CMD_STATUS;

      Protocolo_PreencheAleatorio(dados);

      if (GateKeeper_Pergunta(filaSensor2, &requisicao, &resposta, "PWM"))
      {
        pwm.B[0] = resposta.dados[0];
        pwm.B[1] = resposta.dados[1];
        estado.pwm = pwm.I;
      }
      else
      {
        pwm.I = estado.pwm;
      }

      dados[3] = pwm.B[0];
      dados[4] = pwm.B[1];

      if (GateKeeper_Pergunta(filaReles, &requisicao, &resposta, "Reles"))
      {
        estado.reles[0] = (uint8_t)(resposta.dados[0] ? 1 : 0);
        estado.reles[1] = (uint8_t)(resposta.dados[1] ? 1 : 0);
        estado.reles[2] = (uint8_t)(resposta.dados[2] ? 1 : 0);
      }

      dados[0] = estado.reles[0];
      dados[1] = estado.reles[1];
      dados[2] = estado.reles[2];
      break;

    default:
      return;
  }

  Protocolo_MontaResposta(pacoteResposta, comando, dados);
  UART0_EnviaPacote(pacoteResposta, PROTO_TAMANHO);

  estado.comando = (uint8_t)comando;
  estado.ok++;

  Console_Relatorio(&estado, pacote, pacoteResposta);
}

// Tarefa 1: GateKeeper da UART
void vTaskGateKeeper(void *pvParameters)
{
  uint8_t byte;

  (void)pvParameters;

  for (;;)
  {
    if (UART0_RecebeByte(&byte))
    {
      Protocolo_RecebeByte(byte);

      if (Protocolo_TemPacote())
      {
        GateKeeper_Processa(Protocolo_Pacote());
        Protocolo_LimpaPacote();
      }

      if (estado.erro != Protocolo_Erros())
      {
        estado.erro = Protocolo_Erros();
        Console_PacoteInvalido(estado.erro);
      }
    }
    else
    {
      // Sem bytes para ler: devolve o processador por 1 ms
      vTaskDelay(pdMS_TO_TICKS(1));
    }
  }
}
