#include "sim/generator.h"

#include <stdlib.h>
#include <time.h>

static bool should_stop(Generator *generator) {
	pthread_mutex_lock(&generator->mutex);
	const bool stop = generator->stop;
	pthread_mutex_unlock(&generator->mutex);
	return stop;
}

// Sorteia entre min e max, inclusive
static int draw(unsigned int *seed, int min, int max) {
	return min + rand_r(seed) % (max - min + 1);
}

static void *generator_run(void *arg) {
	Generator *generator = arg;
	const Scenario *scenario = generator->scenario;
	const Map *map = generator->map;

	// rand_r guarda o estado na variável local: a mesma semente gera a mesma sequência de veículos
	unsigned int seed = scenario->seed;
	struct timespec start, now;
	clock_gettime(CLOCK_MONOTONIC, &start);

	for (int i = 0; i < scenario->max_vehicles && !should_stop(generator); i++) {
		clock_gettime(CLOCK_MONOTONIC, &now);
		if (now.tv_sec - start.tv_sec >= scenario->duration_s) break;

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

		const int interval_ms = draw(&seed, scenario->interval_min_ms, scenario->interval_max_ms);
		const struct timespec interval = {interval_ms / 1000, (interval_ms % 1000) * 1000000L};
		nanosleep(&interval, NULL);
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
	// Depois deste join o gerador não escreve mais nada
	pthread_join(generator->thread, NULL);

	for (int i = 0; i < generator->created; i++) {
		vehicle_join(&generator->vehicles[i]);
	}
}

void generator_destroy(Generator *generator) {
	pthread_mutex_destroy(&generator->mutex);
	free(generator->vehicles);
}
