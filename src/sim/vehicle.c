#include "sim/vehicle.h"

#include <time.h>

// De quanto em quanto tempo quem espera na entrada olha de novo o anel
#define ENTRY_CHECK_MS 50

static void sleep_ms(int ms) {
	const struct timespec time = {ms / 1000, (ms % 1000) * 1000000L};
	nanosleep(&time, NULL);
}

static void *vehicle_run(void *arg) {
	Vehicle *vehicle = arg;
	const Position *path = vehicle->route.positions;
	const int step_ms = 1000 / vehicle->speed;

	// Espera a célula de entrada ficar livre: é a fila do acesso
	road_enter(vehicle->road, path[0]);
	vehicle->position = path[0];
	frame_add(vehicle->frame, vehicle->id, path[0]);

	for (int i = 1; i < vehicle->route.length; i++) {
		sleep_ms(step_ms);
		const bool was_in_ring = road_in_ring(vehicle->road, path[i - 1]);
		const bool goes_to_ring = road_in_ring(vehicle->road, path[i]);

		if (!was_in_ring && goes_to_ring) {
			// Primeiro a vaga, que pode demorar, depois a célula: quem dorme no sem_wait não segura célula do anel
			road_take_ring_slot(vehicle->road);

			// Preferência de quem já circula: espera esvaziar a célula do anel anterior à junção
			const Position previous = vehicle->road->previous[path[i].row][path[i].col];
			while (!road_is_free(vehicle->road, previous)) {
				sleep_ms(ENTRY_CHECK_MS);
			}
		}

		// Lock coupling: trava a próxima célula antes de soltar a atual, então o veículo nunca fica sem célula
		road_enter(vehicle->road, path[i]);

		// A tela muda antes de soltar a célula antiga, então nunca mostra dois veículos na mesma célula.
		// Ordem fixa: célula e depois Frame, nunca o contrário
		frame_move(vehicle->frame, vehicle->id, path[i]);
		road_leave(vehicle->road, path[i - 1]);
		vehicle->position = path[i];

		// Já soltou a última célula do anel: devolve a vaga
		if (was_in_ring && !goes_to_ring) road_give_ring_slot(vehicle->road);
	}

	sleep_ms(step_ms);
	frame_finish(vehicle->frame, vehicle->id);
	road_leave(vehicle->road, vehicle->position);
	return NULL;
}

bool vehicle_start(Vehicle *vehicle, const Map *map) {
	if (!map_find_route(map, vehicle->entry, vehicle->exit, &vehicle->route)) return false;

	if (pthread_create(&vehicle->thread, NULL, vehicle_run, vehicle) != 0) {
		route_destroy(&vehicle->route);
		return false;
	}

	return true;
}

void vehicle_join(Vehicle *vehicle) {
	pthread_join(vehicle->thread, NULL);
	route_destroy(&vehicle->route);
}
