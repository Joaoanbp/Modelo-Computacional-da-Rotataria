#ifndef ROTATORIA_ROAD_H
#define ROTATORIA_ROAD_H

#include "core/map.h"

#include <pthread.h>
#include <semaphore.h>

// Ocupação da pista: um mutex por célula. Ter o mutex de uma célula é estar nela,
// então só a thread do veículo que entrou pode sair (destravar)
typedef struct {
	pthread_mutex_t cells[MAP_MAX][MAP_MAX];

	// O anel: células que voltam a si mesmas seguindo a seta principal
	bool in_ring[MAP_MAX][MAP_MAX];
	Position previous[MAP_MAX][MAP_MAX]; // para cada célula do anel, a anterior no anel
	int ring_size;

	// Vagas no anel, começa em ring_size - 1: com uma célula sempre livre, o anel nunca trava (espera circular)
	sem_t ring_slots;
} Road;

// Devolve false se o mapa não tiver anel
bool road_init(Road *road, const Map *map);
void road_destroy(Road *road);

// Bloqueia até a célula ficar livre
void road_enter(Road *road, Position position);
void road_leave(Road *road, Position position);

// Entra se a célula estiver livre, sem bloquear
bool road_try_enter(Road *road, Position position);

// Olha sem bloquear: trava e solta na hora se estiver livre
bool road_is_free(Road *road, Position position);

bool road_in_ring(const Road *road, Position position);

// Antes de entrar no anel e depois de sair dele
void road_take_ring_slot(Road *road);
void road_give_ring_slot(Road *road);

#endif
