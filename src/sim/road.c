#include "sim/road.h"

void road_init(Road *road) {
	for (int row = 0; row < MAP_MAX; row++) {
		for (int col = 0; col < MAP_MAX; col++) {
			pthread_mutex_init(&road->cells[row][col], NULL);
		}
	}
}

void road_destroy(Road *road) {
	for (int row = 0; row < MAP_MAX; row++) {
		for (int col = 0; col < MAP_MAX; col++) {
			pthread_mutex_destroy(&road->cells[row][col]);
		}
	}
}

void road_enter(Road *road, Position position) {
	pthread_mutex_lock(&road->cells[position.row][position.col]);
}

void road_leave(Road *road, Position position) {
	pthread_mutex_unlock(&road->cells[position.row][position.col]);
}
