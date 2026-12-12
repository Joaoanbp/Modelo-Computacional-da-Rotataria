#ifndef ROTATORIA_VEHICLE_H
#define ROTATORIA_VEHICLE_H

#include "core/map.h"
#include "sim/road.h"
#include "sim/stats.h"
#include "ui/frame.h"

#include <pthread.h>

// Cada veículo é uma thread, e só ela altera os próprios dados depois de criada
typedef struct {
	int id;
	int speed; // células por segundo
	int entry; // índice em map->entries
	int exit;  // índice em map->exits
	Position position;
	Route route;

	// Horários de clock_now_s, a main só lê depois do join
	double created_s;
	double entered_s; // conseguiu a célula de entrada
	double ring_entered_s;
	double ring_left_s;
	double finished_s;

	// Durações
	double ring_wait_s; // espera para entrar no anel
	double min_trip_s;  // viagem sem nenhuma espera

	// Compartilhados com as outras threads
	Road *road;
	Frame *frame;
	Stats *stats;

	pthread_t thread;
} Vehicle;

// Calcula a rota e cria a thread
bool vehicle_start(Vehicle *vehicle, const Map *map);

// Espera a thread terminar e libera a rota
void vehicle_join(Vehicle *vehicle);

#endif
