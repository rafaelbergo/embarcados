#ifndef FILAS_H
#define FILAS_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "protocolo.h"

// Handle da tarefa GateKeeper
extern TaskHandle_t tarefaGateKeeper;

// Fila entre o GateKeeper e a Tarefa 2 (Temperatura)
extern QueueHandle_t filaSensor1;

// Fila entre o GateKeeper e a Tarefa 3 (PWM)
extern QueueHandle_t filaSensor2;

// Fila entre o GateKeeper e a Tarefa 4 (Reles)
extern QueueHandle_t filaReles;

#endif
