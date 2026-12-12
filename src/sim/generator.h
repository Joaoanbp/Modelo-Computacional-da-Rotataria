#ifndef ROTATORIA_GENERATOR_H
#define ROTATORIA_GENERATOR_H

#include "core/map.h"
#include "core/scenario.h"
#include "sim/road.h"
#include "sim/vehicle.h"
#include "ui/frame.h"

#include <pthread.h>

// Thread que cria veículos em entradas e intervalos sorteados, até max_veiculos ou duracao_s
typedef struct {
	const Map *map;
	const Scenario *scenario;
	Road *road;
	Frame *frame;
	Stats *stats;
	Vehicle *vehicles; // max_vehicles posições; só o gerador escreve, a main lê depois do join

	pthread_mutex_t mutex; // protege created, done e stop
	int created;
	bool done;
	bool stop;

	pthread_t thread;
} Generator;

bool generator_start(Generator *generator, const Map *map, const Scenario *scenario, Road *road, Frame *frame, Stats *stats);

// Pede para parar de criar veículos (os que já existem terminam o percurso)
void generator_stop(Generator *generator);

// Lê os dois de uma vez, sob o mesmo mutex
void generator_status(Generator *generator, int *created, bool *done);

// Espera o gerador e todos os veículos que ele criou. Depois disso, created e vehicles podem ser lidos sem mutex
void generator_join(Generator *generator);

// Libera o vetor de veículos, depois de ler o que precisar dele
void generator_destroy(Generator *generator);

#endif
