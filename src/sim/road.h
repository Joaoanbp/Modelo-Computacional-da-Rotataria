#ifndef ROTATORIA_ROAD_H
#define ROTATORIA_ROAD_H

#include "core/map.h"

#include <pthread.h>

// Ocupação da pista: um mutex por célula. Ter o mutex de uma célula é estar nela,
// então só a thread do veículo que entrou pode sair (destravar)
typedef struct {
	pthread_mutex_t cells[MAP_MAX][MAP_MAX];
} Road;

void road_init(Road *road);
void road_destroy(Road *road);

// Bloqueia até a célula ficar livre
void road_enter(Road *road, Position position);
void road_leave(Road *road, Position position);

#endif
