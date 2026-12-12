#include "sim/vehicle.h"
#include "core/clock.h"

// De quanto em quanto tempo quem espera para entrar olha o anel de novo
#define RING_CHECK_MS 50

static void enter_road(Vehicle *vehicle, Position entry) {
	if (!road_try_enter(vehicle->road, entry)) {
		stats_queue_join(vehicle->stats, vehicle->entry);
		road_enter(vehicle->road, entry);
		stats_queue_leave(vehicle->stats, vehicle->entry);
	}

	vehicle->entered_s = clock_now_s();
	vehicle->position = entry;
	frame_add(vehicle->frame, vehicle->id, entry);
}

// Espera uma vaga no anel e dá preferência para quem já está circulando
static void wait_for_ring(Vehicle *vehicle, Position junction) {
	const double start_s = clock_now_s();
	road_take_ring_slot(vehicle->road);

	const Position previous = vehicle->road->previous[junction.row][junction.col];
	while (!road_is_free(vehicle->road, previous)) {
		sleep_ms(RING_CHECK_MS);
	}

	vehicle->ring_wait_s = clock_now_s() - start_s;
}

// Trava a próxima célula antes de soltar a atual, então o veículo nunca fica sem lugar
static void move_to(Vehicle *vehicle, Position next) {
	const Position current = vehicle->position;
	road_enter(vehicle->road, next);

	// A tela muda antes de soltar a célula, senão mostraria dois veículos no mesmo lugar
	frame_move(vehicle->frame, vehicle->id, next);
	vehicle->position = next;
	road_leave(vehicle->road, current);
}

static void leave_road(Vehicle *vehicle) {
	frame_finish(vehicle->frame, vehicle->id);
	vehicle->finished_s = clock_now_s();

	const double trip_s = vehicle->finished_s - vehicle->created_s;
	stats_finish(vehicle->stats, trip_s, trip_s - vehicle->min_trip_s);
	road_leave(vehicle->road, vehicle->position);
}

static void *vehicle_run(void *arg) {
	Vehicle *vehicle = arg;
	const Position *path = vehicle->route.positions;
	const int step_ms = 1000 / vehicle->speed;
	vehicle->min_trip_s = vehicle->route.length * step_ms / 1000.0;

	enter_road(vehicle, path[0]);
	sleep_ms(step_ms);

	for (int i = 1; i < vehicle->route.length; i++) {
		const bool was_in_ring = road_in_ring(vehicle->road, path[i - 1]);
		const bool goes_to_ring = road_in_ring(vehicle->road, path[i]);

		if (!was_in_ring && goes_to_ring) {
			wait_for_ring(vehicle, path[i]);
			move_to(vehicle, path[i]);
			vehicle->ring_entered_s = clock_now_s();
		} else if (was_in_ring && !goes_to_ring) {
			move_to(vehicle, path[i]);
			road_give_ring_slot(vehicle->road);
			vehicle->ring_left_s = clock_now_s();
		} else {
			move_to(vehicle, path[i]);
		}

		sleep_ms(step_ms);
	}

	leave_road(vehicle);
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
