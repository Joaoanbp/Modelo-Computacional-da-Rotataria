#ifndef ROTATORIA_ROAD_H
#define ROTATORIA_ROAD_H

#include "core/map.h"

#include <pthread.h>
#include <semaphore.h>

// Cada célula tem um mutex, e quem está na célula é quem está com o mutex dela
typedef struct {
	pthread_mutex_t cells[MAP_MAX][MAP_MAX];

	// Faz parte do anel a célula que volta nela mesma seguindo as setas
	bool in_ring[MAP_MAX][MAP_MAX];
	Position previous[MAP_MAX][MAP_MAX]; // a célula anterior no anel
	int ring_size;

	// Começa com uma vaga a menos que o anel, assim sempre sobra uma célula livre e não dá deadlock
	sem_t ring_slots;
} Road;

// Devolve false se o mapa não tiver anel
bool road_init(Road *road, const Map *map);
void road_destroy(Road *road);

// Espera até a célula ficar livre
void road_enter(Road *road, Position position);
void road_leave(Road *road, Position position);

// Entra só se a célula estiver livre, sem esperar
bool road_try_enter(Road *road, Position position);

// Só olha se está livre, sem ficar na célula
bool road_is_free(Road *road, Position position);

bool road_in_ring(const Road *road, Position position);

// Pega a vaga antes de entrar no anel e devolve depois de sair
void road_take_ring_slot(Road *road);
void road_give_ring_slot(Road *road);

#endif
