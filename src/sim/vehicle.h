#ifndef ROTATORIA_VEHICLE_H
#define ROTATORIA_VEHICLE_H

#include "core/map.h"
#include "sim/road.h"
#include "ui/frame.h"

#include <pthread.h>

// Um veículo = uma thread
typedef struct {
	int id;
	int speed; // células por segundo
	int entry; // índice em map->entries
	int exit;  // índice em map->exits
	Position position; // só a thread do próprio veículo escreve; os outros leem o Frame
	Route route;

	// Compartilhados com as outras threads
	Road *road;
	Frame *frame;

	pthread_t thread;
} Vehicle;

// Calcula a rota e cria a thread. Devolve false se não conseguir
bool vehicle_start(Vehicle *vehicle, const Map *map);

// Espera a thread terminar e libera a rota
void vehicle_join(Vehicle *vehicle);

#endif
