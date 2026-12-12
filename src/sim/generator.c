#include "sim/generator.h"
#include "core/clock.h"

#include <stdlib.h>

static bool should_stop(Generator *generator) {
	pthread_mutex_lock(&generator->mutex);
	const bool stop = generator->stop;
	pthread_mutex_unlock(&generator->mutex);
	return stop;
}

// Sorteia um número de min até max
static int draw(unsigned int *seed, int min, int max) {
	return min + rand_r(seed) % (max - min + 1);
}

static void *generator_run(void *arg) {
	Generator *generator = arg;
	const Scenario *scenario = generator->scenario;
	const Map *map = generator->map;

	// Com a mesma semente, os veículos sorteados são sempre os mesmos
	unsigned int seed = scenario->seed;
	const double start_s = clock_now_s();

	for (int i = 0; i < scenario->max_vehicles && !should_stop(generator); i++) {
		if (clock_now_s() - start_s >= scenario->duration_s) break;

		Vehicle *vehicle = &generator->vehicles[i];
		*vehicle = (Vehicle){
			.id = i + 1,
			.speed = draw(&seed, scenario->speed_min, scenario->speed_max),
			.entry = draw(&seed, 0, map->entry_count - 1),
			.exit = draw(&seed, 0, map->exit_count - 1),
			.road = generator->road,
			.frame = generator->frame,
			.stats = generator->stats,
			.created_s = clock_now_s(),
		};

		if (!vehicle_start(vehicle, map)) break;

		pthread_mutex_lock(&generator->mutex);
		generator->created++;
		pthread_mutex_unlock(&generator->mutex);

		sleep_ms(draw(&seed, scenario->interval_min_ms, scenario->interval_max_ms));
	}

	pthread_mutex_lock(&generator->mutex);
	generator->done = true;
	pthread_mutex_unlock(&generator->mutex);
	return NULL;
}

bool generator_start(Generator *generator, const Map *map, const Scenario *scenario, Road *road, Frame *frame, Stats *stats) {
	*generator = (Generator){
		.map = map,
		.scenario = scenario,
		.road = road,
		.frame = frame,
		.stats = stats,
		.vehicles = calloc(scenario->max_vehicles, sizeof(Vehicle)),
	};

	if (!generator->vehicles) return false;

	pthread_mutex_init(&generator->mutex, NULL);
	if (pthread_create(&generator->thread, NULL, generator_run, generator) != 0) {
		pthread_mutex_destroy(&generator->mutex);
		free(generator->vehicles);
		return false;
	}

	return true;
}

void generator_stop(Generator *generator) {
	pthread_mutex_lock(&generator->mutex);
	generator->stop = true;
	pthread_mutex_unlock(&generator->mutex);
}

void generator_status(Generator *generator, int *created, bool *done) {
	pthread_mutex_lock(&generator->mutex);
	*created = generator->created;
	*done = generator->done;
	pthread_mutex_unlock(&generator->mutex);
}

void generator_join(Generator *generator) {
	pthread_join(generator->thread, NULL);

	for (int i = 0; i < generator->created; i++) {
		vehicle_join(&generator->vehicles[i]);
	}
}

void generator_destroy(Generator *generator) {
	pthread_mutex_destroy(&generator->mutex);
	free(generator->vehicles);
}
