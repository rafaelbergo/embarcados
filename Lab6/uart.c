#define PART_TM4C1294NCPDT 1

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "uart.h"

#define TAM_BUFFER_RX 256

static volatile uint8_t bufferRx[TAM_BUFFER_RX];
static volatile uint16_t posEscrita;
static volatile uint16_t posLeitura;

void UART0_Handler(void);

void UART0_Init(uint32_t ui32Clock)
{
  SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
  SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA)) { }
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0)) { }

  GPIOPinConfigure(GPIO_PA0_U0RX);
  GPIOPinConfigure(GPIO_PA1_U0TX);
  GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

  // 115200, 8 bits, sem paridade, 1 stop bit
  UARTClockSourceSet(UART0_BASE, UART_CLOCK_SYSTEM);
  UARTConfigSetExpClk(UART0_BASE, ui32Clock, UART_BAUD_RATE,
                      UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE |
                      UART_CONFIG_PAR_NONE);

  // FIFO: evita perda de bytes enquanto o GateKeeper imprime o console ou espera a resposta de uma tarefa
  UARTFIFOLevelSet(UART0_BASE, UART_FIFO_TX4_8, UART_FIFO_RX4_8);
  UARTFIFOEnable(UART0_BASE);

  posEscrita = 0;
  posLeitura = 0;

  // Recepcao por interrupcao (RX e timeout de recepcao)
  UARTIntRegister(UART0_BASE, UART0_Handler);
  UARTIntEnable(UART0_BASE, UART_INT_RX | UART_INT_RT);

  IntEnable(INT_UART0);
}

void UART0_Handler(void)
{
  uint32_t status;
  uint16_t proxima;
  uint8_t byte;

  status = UARTIntStatus(UART0_BASE, true);
  UARTIntClear(UART0_BASE, status);

  while (UARTCharsAvail(UART0_BASE))
  {
    byte = (uint8_t)UARTCharGetNonBlocking(UART0_BASE);

    proxima = (uint16_t)((posEscrita + 1) % TAM_BUFFER_RX);

    // Buffer cheio: descarta o byte novo para nao sobrescrever dado nao lido
    if (proxima != posLeitura)
    {
      bufferRx[posEscrita] = byte;
      posEscrita = proxima;
    }
  }
}

uint8_t UART0_RecebeByte(uint8_t *pui8Byte)
{
  if (posLeitura == posEscrita)
  {
    return 0;
  }

  *pui8Byte = bufferRx[posLeitura];
  posLeitura = (uint16_t)((posLeitura + 1) % TAM_BUFFER_RX);

  return 1;
}

void UART0_EnviaPacote(const uint8_t *pui8Pacote, uint32_t ui32Tamanho)
{
  uint32_t indice;

  for (indice = 0; indice < ui32Tamanho; indice++)
  {
    UARTCharPut(UART0_BASE, pui8Pacote[indice]);
  }
}
