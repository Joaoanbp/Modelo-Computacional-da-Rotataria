#ifndef ROTATORIA_GENERATOR_H
#define ROTATORIA_GENERATOR_H

#include "core/map.h"
#include "core/scenario.h"
#include "sim/road.h"
#include "sim/vehicle.h"
#include "ui/frame.h"

#include <pthread.h>

// Thread que sorteia e cria os veículos, até chegar em max_veiculos ou duracao_s
typedef struct {
	const Map *map;
	const Scenario *scenario;
	Road *road;
	Frame *frame;
	Stats *stats;
	Vehicle *vehicles; // a main só lê depois do join

	pthread_mutex_t mutex; // protege created, done e stop
	int created;
	bool done;
	bool stop;

	pthread_t thread;
} Generator;

bool generator_start(Generator *generator, const Map *map, const Scenario *scenario, Road *road, Frame *frame, Stats *stats);

// Para de criar veículos, os que já existem terminam o percurso
void generator_stop(Generator *generator);

// Quantos veículos já foram criados e se o gerador terminou
void generator_status(Generator *generator, int *created, bool *done);

// Espera o gerador e todos os veículos, depois disso dá para ler tudo sem mutex
void generator_join(Generator *generator);

void generator_destroy(Generator *generator);

#endif
