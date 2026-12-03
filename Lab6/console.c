#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "driverlib/uart.h"
#include "uart.h"
#include "protocolo.h"
#include "console.h"

// Envia um caractere (bloqueia enquanto a FIFO de transmissao esta cheia)
void Console_Byte(uint8_t byte)
{
  UARTCharPut(UART0_BASE, (unsigned char)byte);
}

// Envia uma string terminada em '\0'
void Console_Texto(const char *texto)
{
  while (*texto != '\0')
  {
    UARTCharPut(UART0_BASE, (unsigned char)(*texto));
    texto++;
  }
}

// Fim de linha no padrao do terminal serial (\r\n)
void Console_QuebraLinha(void)
{
  Console_Byte('\r');
  Console_Byte('\n');
}

// Envia um inteiro sem sinal em decimal, sem zeros a esquerda
void Console_UInt(uint32_t valor)
{
  char digitos[10];
  uint8_t quantidade;

  if (valor == 0)
  {
    Console_Byte('0');
    return;
  }

  quantidade = 0;
  while ((valor > 0) && (quantidade < 10))
  {
    digitos[quantidade] = (char)('0' + (valor % 10));
    valor = valor / 10;
    quantidade++;
  }

  while (quantidade > 0)
  {
    quantidade--;
    Console_Byte((uint8_t)digitos[quantidade]);
  }
}

// Envia bytes em hexadecimal separados por espaco ("23 50 49 ...")
void Console_Hex(const uint8_t *dados, uint32_t tamanho)
{
  static const char hexa[] = "0123456789ABCDEF";
  uint32_t i;

  for (i = 0; i < tamanho; i++)
  {
    if (i > 0)
    {
      Console_Byte(' ');
    }

    Console_Byte((uint8_t)hexa[(dados[i] >> 4) & 0x0F]);
    Console_Byte((uint8_t)hexa[dados[i] & 0x0F]);
  }
}

// Envia um float com 2 casas decimais
void Console_Float2(float valor)
{
  int32_t centesimos;
  uint32_t inteiro;
  uint32_t decimal;

  if (valor < 0.0f)
  {
    Console_Byte('-');
    valor = -valor;
  }

  // Fora da faixa representavel: evita estouro do inteiro
  if (valor > 999999.0f)
  {
    Console_Texto("---.--");
    return;
  }

  centesimos = (int32_t)((valor * 100.0f) + 0.5f);
  inteiro = (uint32_t)(centesimos / 100);
  decimal = (uint32_t)(centesimos % 100);

  Console_UInt(inteiro);
  Console_Byte('.');
  Console_Byte((uint8_t)('0' + (decimal / 10)));
  Console_Byte((uint8_t)('0' + (decimal % 10)));
}

void Console_Inicio(void)
{
  Console_QuebraLinha();
  Console_Texto("=================================================");
  Console_QuebraLinha();
  Console_Texto(" ELF74 - Sistemas Embarcados - Laboratorio 6");
  Console_QuebraLinha();
  Console_Texto(" FreeRTOS + TivaWare - EK-TM4C1294XL");
  Console_QuebraLinha();
  Console_Texto(" UART0: 115200 8N1 | pacote de 14 bytes");
  Console_QuebraLinha();
  Console_Texto(" CheckSum = soma de b00 ate b10");
  Console_QuebraLinha();
  Console_Texto(" Tarefas: GateKeeper(3) Temp(2) PWM(2) Reles(2)");
  Console_QuebraLinha();
  Console_Texto("=================================================");
  Console_QuebraLinha();
  Console_Texto("Aguardando pacotes do PC...");
  Console_QuebraLinha();
  Console_QuebraLinha();
}

/* Relatorio de um pacote processado:
     [RX] <14 bytes em hexa>  <comando>
          <resultado decodificado>
     [TX] <14 bytes em hexa>  OK=<n> ERR=<n> */
void Console_Relatorio(const ConsoleEstado *estado,
                       const uint8_t *pacoteRecebido,
                       const uint8_t *pacoteEnviado)
{
  Console_Texto("[RX] ");
  Console_Hex(pacoteRecebido, PROTO_TAMANHO);
  Console_Texto("  ");
  Console_Texto(Protocolo_NomeComando((ComandoId)estado->comando));
  Console_QuebraLinha();

  switch (estado->comando)
  {
    case CMD_PING:
      Console_Texto("[T1] PING recebido - PONG devolvido pelo GateKeeper");
      break;

    case CMD_TEMPERATURA:
      Console_Texto("[T2] T = ");
      Console_Float2(estado->entrada);
      Console_Texto(" * 7/3 * raiz(5) = ");
      Console_Float2(estado->temperatura);
      break;

    case CMD_PWM:
      Console_Texto("[T3] Brilho do LED4 (PWM) = ");
      Console_UInt(estado->pwm);
      Console_Texto(" %");
      break;

    case CMD_RELES:
      Console_Texto("[T4] Reles: R0=");
      Console_UInt(estado->reles[0]);
      Console_Texto(" R1=");
      Console_UInt(estado->reles[1]);
      Console_Texto(" R2=");
      Console_UInt(estado->reles[2]);
      break;

    case CMD_STATUS:
      Console_Texto("[T3+T4] Status: R0=");
      Console_UInt(estado->reles[0]);
      Console_Texto(" R1=");
      Console_UInt(estado->reles[1]);
      Console_Texto(" R2=");
      Console_UInt(estado->reles[2]);
      Console_Texto("  PWM=");
      Console_UInt(estado->pwm);
      Console_Texto(" %");
      break;

    default:
      Console_Texto("[--] comando sem tratamento");
      break;
  }

  Console_QuebraLinha();

  Console_Texto("[TX] ");
  Console_Hex(pacoteEnviado, PROTO_TAMANHO);
  Console_Texto("  OK=");
  Console_UInt(estado->ok);
  Console_Texto(" ERR=");
  Console_UInt(estado->erro);
  Console_QuebraLinha();
  Console_QuebraLinha();
}

// Pacote descartado: CheckSum errado, Start/Stop invalido ou comando desconhecido
void Console_PacoteInvalido(uint16_t erros)
{
  Console_Texto("[!!] Pacote descartado (CheckSum/formato invalido)  ERR=");
  Console_UInt(erros);
  Console_QuebraLinha();
}

// Aviso de tarefa que nao respondeu dentro do tempo previsto
void Console_TempoEsgotado(const char *tarefa)
{
  Console_Texto("[!!] Tarefa ");
  Console_Texto(tarefa);
  Console_Texto(" nao respondeu no tempo previsto");
  Console_QuebraLinha();
}
