#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

typedef struct
{
  uint8_t  comando;      // ultimo comando processado (ComandoId) 
  uint8_t  reles[3];     // R0, R1 e R2 (0 = OFF, 1 = ON)         
  uint16_t pwm;          // brilho atual do PWM (0 a 100 %)       
  float    entrada;      // float recebido do PC no comando TS    
  float    temperatura;  // temperatura calculada pela Tarefa 2   
  uint16_t ok;           // pacotes validos processados           
  uint16_t erro;         // pacotes descartados (CheckSum/formato)
} ConsoleEstado;

void Console_Inicio(void);
void Console_Relatorio(const ConsoleEstado *estado, const uint8_t *pacoteRecebido, const uint8_t *pacoteEnviado);
void Console_PacoteInvalido(uint16_t erros);
void Console_TempoEsgotado(const char *tarefa);

void Console_Texto(const char *texto);
void Console_Byte(uint8_t byte);
void Console_UInt(uint32_t valor);
void Console_Hex(const uint8_t *dados, uint32_t tamanho);
void Console_Float2(float valor);
void Console_QuebraLinha(void);

#endif
