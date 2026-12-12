#include "sim/stats.h"

#include <time.h>

void stats_init(Stats *stats) {
	*stats = (Stats){0};
	pthread_mutex_init(&stats->mutex, NULL);
}

void stats_destroy(Stats *stats) {
	pthread_mutex_destroy(&stats->mutex);
}

void stats_queue_join(Stats *stats, int entry) {
	pthread_mutex_lock(&stats->mutex);
	stats->queue[entry]++;
	if (stats->queue[entry] > stats->max_queue[entry]) stats->max_queue[entry] = stats->queue[entry];
	pthread_mutex_unlock(&stats->mutex);
}

void stats_queue_leave(Stats *stats, int entry) {
	pthread_mutex_lock(&stats->mutex);
	stats->queue[entry]--;
	pthread_mutex_unlock(&stats->mutex);
}

void stats_finish(Stats *stats, double trip_s, double wait_s) {
	if (wait_s < 0) wait_s = 0;

	pthread_mutex_lock(&stats->mutex);
	stats->finished++;
	stats->trip_sum += trip_s;
	stats->wait_sum += wait_s;
	if (trip_s > stats->trip_max) stats->trip_max = trip_s;
	if (wait_s > stats->wait_max) stats->wait_max = wait_s;
	pthread_mutex_unlock(&stats->mutex);
}

StatsView stats_view(Stats *stats, Road *road) {
	StatsView view = {.ring_slots = road->ring_size - 1};

	pthread_mutex_lock(&stats->mutex);
	for (int i = 0; i < ACCESS_MAX; i++) {
		view.queue_total += stats->queue[i];
		if (stats->max_queue[i] > view.queue_max) view.queue_max = stats->max_queue[i];
	}

	view.finished = stats->finished;
	if (stats->finished > 0) {
		view.trip_mean = stats->trip_sum / stats->finished;
		view.wait_mean = stats->wait_sum / stats->finished;
	}

	view.trip_max = stats->trip_max;
	view.wait_max = stats->wait_max;
	pthread_mutex_unlock(&stats->mutex);

	// O semáforo tem a própria sincronização: sem_getvalue lê as vagas livres agora
	int free_slots;
	sem_getvalue(&road->ring_slots, &free_slots);
	view.ring_used = view.ring_slots - free_slots;
	return view;
}

double clock_now_s(void) {
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return now.tv_sec + now.tv_nsec / 1e9;
}
