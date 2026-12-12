#ifndef ROTATORIA_VEHICLE_H
#define ROTATORIA_VEHICLE_H

#include "core/map.h"
#include "sim/road.h"
#include "sim/stats.h"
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

	// Tempos em segundos de clock_now_s. O gerador escreve created_s antes de criar a thread;
	// o resto só a thread do veículo escreve, e a main lê depois do join
	double created_s;
	double entered_s;  // conseguiu a célula de entrada
	double finished_s; // saiu da grade
	double ring_wait_s; // esperando vaga e preferência para entrar no anel
	double min_trip_s;  // a viagem sem nenhuma espera: passos x tempo de um passo
	double ring_entered_s; // conseguiu a célula de junção
	double ring_left_s;    // soltou a última célula do anel

	// Compartilhados com as outras threads
	Road *road;
	Frame *frame;
	Stats *stats;

	pthread_t thread;
} Vehicle;

// Calcula a rota e cria a thread. Devolve false se não conseguir
bool vehicle_start(Vehicle *vehicle, const Map *map);

// Espera a thread terminar e libera a rota
void vehicle_join(Vehicle *vehicle);

#endif
