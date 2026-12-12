#ifndef ROTATORIA_STATS_H
#define ROTATORIA_STATS_H

#include "core/map.h"
#include "sim/road.h"

#include <pthread.h>

// Números que várias threads alteram ao mesmo tempo
typedef struct {
	pthread_mutex_t mutex;
	int queue[ACCESS_MAX];     // veículos esperando em cada entrada
	int max_queue[ACCESS_MAX]; // maior fila que cada entrada já teve

	// Só dos veículos que já saíram
	int finished;
	double trip_sum, trip_max;
	double wait_sum, wait_max;
} Stats;

// Cópia dos números para mostrar na tela
typedef struct {
	int queue_total; // soma de todas as entradas
	int queue_max;   // maior fila que uma única entrada já teve
	int finished;
	double trip_mean, trip_max;
	double wait_mean, wait_max;
	int ring_used; // vagas do anel em uso
	int ring_slots;
} StatsView;

void stats_init(Stats *stats);
void stats_destroy(Stats *stats);

// Antes e depois de esperar a célula de entrada
void stats_queue_join(Stats *stats, int entry);
void stats_queue_leave(Stats *stats, int entry);

// Quando o veículo sai do mapa
void stats_finish(Stats *stats, double trip_s, double wait_s);

StatsView stats_view(Stats *stats, Road *road);

#endif
