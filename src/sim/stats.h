#ifndef ROTATORIA_STATS_H
#define ROTATORIA_STATS_H

#include "core/map.h"

#include <pthread.h>

// Estado que muda enquanto a simulação roda e que várias threads alteram.
// Os tempos de cada veículo não moram aqui: cada thread escreve só no próprio Vehicle
typedef struct {
	pthread_mutex_t mutex; // protege as filas
	int queue[ACCESS_MAX];     // veículos esperando a célula de cada entrada agora
	int max_queue[ACCESS_MAX]; // o maior valor que queue já teve
} Stats;

void stats_init(Stats *stats);
void stats_destroy(Stats *stats);

// Chamadas pelo veículo antes e depois de conseguir a célula de entrada
void stats_queue_join(Stats *stats, int entry);
void stats_queue_leave(Stats *stats, int entry);

// Segundos de um relógio que só anda para frente (CLOCK_MONOTONIC)
double clock_now_s(void);

#endif
