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

double clock_now_s(void) {
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return now.tv_sec + now.tv_nsec / 1e9;
}
