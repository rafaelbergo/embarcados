#include <stdint.h>
#include <string.h>
#include "protocolo.h"

static uint8_t pacoteRecebido[PROTO_TAMANHO];
static uint8_t contador;
static uint8_t pacotePronto;
static uint16_t pacotesComErro;
static uint32_t semente;

static uint8_t Protocolo_Random(void)
{
  semente = (semente * 1664525u) + 1013904223u;

  return (uint8_t)(semente >> 16);
}

void Protocolo_Init(void)
{
  contador = 0;
  pacotePronto = 0;
  pacotesComErro = 0;
  semente = 0x2545F491u;
}

uint16_t Protocolo_Erros(void)
{
  return pacotesComErro;
}

void Protocolo_PreencheAleatorio(uint8_t *dados)
{
  uint8_t i;

  for (i = 0; i < (PROTO_TAM_DADOS - 1); i++)
  {
    dados[i] = Protocolo_Random();
  }

  dados[PROTO_TAM_DADOS - 1] = 0;
}

ComandoId Protocolo_Comando(const uint8_t *pacote)
{
  uint8_t c1 = pacote[PROTO_POS_CMD];
  uint8_t c2 = pacote[PROTO_POS_CMD + 1];

  if ((c1 == 'P') && (c2 == 'I')) return CMD_PING;
  if ((c1 == 'T') && (c2 == 'S')) return CMD_TEMPERATURA;
  if ((c1 == 'P') && (c2 == 'S')) return CMD_PWM;
  if ((c1 == 'R') && (c2 == 'A')) return CMD_RELES;
  if ((c1 == 'S') && (c2 == 'S')) return CMD_STATUS;

  return CMD_NENHUM;
}

const char *Protocolo_NomeComando(ComandoId comando)
{
  switch (comando)
  {
    case CMD_PING:        return "PI";
    case CMD_TEMPERATURA: return "TS";
    case CMD_PWM:         return "PS";
    case CMD_RELES:       return "RA";
    case CMD_STATUS:      return "SS";
    default:              return "--";
  }
}

uint16_t Protocolo_CheckSum(const uint8_t *pacote)
{
  uint16_t soma = 0;
  uint8_t i;

  for (i = 0; i < PROTO_CHECKSUM_BYTES; i++)
  {
    soma = (uint16_t)(soma + pacote[i]);
  }

  return soma;
}

uint8_t Protocolo_CheckSumConfere(const uint8_t *pacote)
{
  uint16_t recebido;
  uint16_t soma11;
  uint16_t soma10;
  uint8_t i;

  recebido = (uint16_t)pacote[PROTO_POS_CHECKSUM];
  recebido = (uint16_t)(recebido | ((uint16_t)pacote[PROTO_POS_CHECKSUM + 1] << 8));

  soma11 = Protocolo_CheckSum(pacote);
  soma10 = 0;
  
  for (i = 0; i < (PROTO_CHECKSUM_BYTES - 1); i++)
  {
    soma10 = (uint16_t)(soma10 + pacote[i]);
  }

  if (recebido == soma11) return 1;
  if (recebido == soma10) return 1;

  return 0;
}

static uint8_t Protocolo_Valida(const uint8_t *pacote)
{
  if (pacote[PROTO_POS_INICIO] != PROTO_INICIO_CMD) return 0;
  if (pacote[PROTO_POS_FIM] != PROTO_FIM_CMD) return 0;
  if (Protocolo_Comando(pacote) == CMD_NENHUM) return 0;
  if (!Protocolo_CheckSumConfere(pacote)) return 0;

  return 1;
}

static void Protocolo_Realinhamento(void)
{
  uint8_t i;

  for (i = 1; i < PROTO_TAMANHO; i++)
  {
    if (pacoteRecebido[i] == PROTO_INICIO_CMD)
    {
      memmove(pacoteRecebido, &pacoteRecebido[i], (uint32_t)(PROTO_TAMANHO - i));
      contador = (uint8_t)(PROTO_TAMANHO - i);
      return;
    }
  }

  contador = 0;
}

void Protocolo_RecebeByte(uint8_t byte)
{
  if (contador == 0)
  {
    if (byte == PROTO_INICIO_CMD)
    {
      pacoteRecebido[0] = byte;
      contador = 1;
    }
    return;
  }

  pacoteRecebido[contador] = byte;
  contador++;

  if (contador < PROTO_TAMANHO)
  {
    return;
  }

  if (Protocolo_Valida(pacoteRecebido))
  {
    pacotePronto = 1;
    contador = 0;
    return;
  }

  pacotesComErro++;
  Protocolo_Realinhamento();
}

uint8_t Protocolo_TemPacote(void)
{
  return pacotePronto;
}

const uint8_t *Protocolo_Pacote(void)
{
  return pacoteRecebido;
}

void Protocolo_LimpaPacote(void)
{
  pacotePronto = 0;
}

static void Protocolo_ComandoResposta(ComandoId comando, uint8_t *c1, uint8_t *c2)
{
  switch (comando)
  {
    case CMD_PING:        *c1 = 'P'; *c2 = 'O'; break;
    case CMD_TEMPERATURA: *c1 = 'T'; *c2 = 'R'; break;
    case CMD_PWM:         *c1 = 'P'; *c2 = 'R'; break;
    case CMD_RELES:       *c1 = 'R'; *c2 = 'R'; break;
    case CMD_STATUS:      *c1 = 'S'; *c2 = 'R'; break;
    default:              *c1 = '?'; *c2 = '?'; break;
  }
}

void Protocolo_MontaResposta(uint8_t *pacote, ComandoId comando, const uint8_t *dados)
{
  uschecksum2byte checksum;
  pacote[PROTO_POS_INICIO] = PROTO_INICIO_RSP;

  Protocolo_ComandoResposta(comando, &pacote[PROTO_POS_CMD], &pacote[PROTO_POS_CMD + 1]);
  memcpy(&pacote[PROTO_POS_DADOS], dados, PROTO_TAM_DADOS);

  pacote[PROTO_POS_CHECKSUM - 1] = 0;
  checksum.I = Protocolo_CheckSum(pacote);
  pacote[PROTO_POS_CHECKSUM] = checksum.B[0];
  pacote[PROTO_POS_CHECKSUM + 1] = checksum.B[1];
  pacote[PROTO_POS_FIM] = PROTO_FIM_RSP;
}
