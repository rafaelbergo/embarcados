#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include <stdint.h>

/* ---------------------------------------------------------------------------
   Pacote de tamanho fixo: 14 bytes
     b00        - Start Byte '#' (PC -> placa) / '@' (placa -> PC)
     b01 - b02  - Comando    2 caracteres
     b03 - b10  - Dados      8 bytes
     b11 - b12  - CheckSum   16 bits (unsigned short int, little endian)
     b13        - Stop Byte  '@' (PC -> placa) / '#' (placa -> PC)
   --------------------------------------------------------------------------- */

#define PROTO_TAMANHO           14

#define PROTO_POS_INICIO        0
#define PROTO_POS_CMD           1
#define PROTO_POS_DADOS         3
#define PROTO_POS_CHECKSUM      11
#define PROTO_POS_FIM           13

#define PROTO_INICIO_CMD        '#'
#define PROTO_FIM_CMD           '@'
#define PROTO_INICIO_RSP        '@'
#define PROTO_FIM_RSP           '#'

#define PROTO_TAM_DADOS         8
#define PROTO_TAM_CHECKSUM      2
#define PROTO_CHECKSUM_BYTES    11

// Comandos do PC (campo b01 - b02)
typedef enum
{
  CMD_NENHUM = 0,
  CMD_PING,          // "PI" - PC -> placa : PING
  CMD_TEMPERATURA,   // "TS" - PC -> placa : solicita a temperatura 
  CMD_PWM,           // "PS" - PC -> placa : define o brilho do PWM 
  CMD_RELES,         // "RA" - PC -> placa : aciona os reles       
  CMD_STATUS         // "SS" - PC -> placa : pede o status        
} ComandoId;

// Tipos de mensagem trocadas nas filas entre o GateKeeper e as tarefas
#define MSG_REQUISICAO  0
#define MSG_RESPOSTA    1

typedef struct
{
  uint8_t tipo;                    // MSG_REQUISICAO ou MSG_RESPOSTA
  uint8_t comando;                 // ComandoId                     
  uint8_t dados[PROTO_TAM_DADOS];  // mesmo conteudo de b03 - b10
} ProtoMensagem;

typedef union
{
  float F;       // valor float         
  uint8_t B[4];  // 4 bytes do float     
} usfloat2byte;

typedef union
{
  uint16_t I;    // valor de 16 bits     
  uint8_t B[2];  // 2 bytes do valor     
} usuint16_2byte;

typedef union
{
  uint16_t I;     // CheckSum de 16 bits
  uint8_t B[2];   // 2 bytes do CheckSum 
} uschecksum2byte;

void Protocolo_Init(void);
void Protocolo_RecebeByte(uint8_t byte);
uint8_t Protocolo_TemPacote(void);
const uint8_t *Protocolo_Pacote(void);
void Protocolo_LimpaPacote(void);
uint16_t Protocolo_Erros(void);
ComandoId Protocolo_Comando(const uint8_t *pacote);
const char *Protocolo_NomeComando(ComandoId comando);
uint16_t Protocolo_CheckSum(const uint8_t *pacote);
uint8_t Protocolo_CheckSumConfere(const uint8_t *pacote);
void Protocolo_MontaResposta(uint8_t *pacote, ComandoId comando, const uint8_t *dados);
void Protocolo_PreencheAleatorio(uint8_t *dados);

#endif
