#ifndef ROTATORIA_STATS_H
#define ROTATORIA_STATS_H

#include "core/map.h"
#include "sim/road.h"

#include <pthread.h>

// Estado que muda enquanto a simulação roda e que várias threads alteram.
// Os tempos de cada veículo não moram aqui: cada thread escreve só no próprio Vehicle
typedef struct {
	pthread_mutex_t mutex; // protege tudo abaixo
	int queue[ACCESS_MAX];     // veículos esperando a célula de cada entrada agora
	int max_queue[ACCESS_MAX]; // o maior valor que queue já teve

	// Veículos que já saíram, para as estatísticas ao vivo
	int finished;
	double trip_sum, trip_max;
	double wait_sum, wait_max;
} Stats;

// O que a interface mostra, copiado de uma vez sob o mutex
typedef struct {
	int queue_total; // somando os acessos, agora
	int queue_max;   // a maior fila que um único acesso já teve; não é o máximo de queue_total
	int finished;
	double trip_mean, trip_max;
	double wait_mean, wait_max;
	int ring_used; // vagas do anel reservadas agora
	int ring_slots;
} StatsView;

void stats_init(Stats *stats);
void stats_destroy(Stats *stats);

// Chamadas pelo veículo antes e depois de conseguir a célula de entrada
void stats_queue_join(Stats *stats, int entry);
void stats_queue_leave(Stats *stats, int entry);

// Chamada pelo veículo ao sair da grade
void stats_finish(Stats *stats, double trip_s, double wait_s);

StatsView stats_view(Stats *stats, Road *road);

// Segundos de um relógio que só anda para frente (CLOCK_MONOTONIC)
double clock_now_s(void);

#endif
