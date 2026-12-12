#include "sim/road.h"

// Segue a seta principal (nunca a da bifurcação) e vê se volta ao ponto de partida
static bool returns_to_itself(const Map *map, Position start) {
	Position position = start;
	for (int step = 0; step < map->rows * map->cols; step++) {
		const Cell *cell = map_cell(map, position);
		if (!cell || cell->direction == '.' || cell->is_exit) return false;

		position = map_next(position, cell->direction);
		if (position.row == start.row && position.col == start.col) return true;
	}

	return false;
}

bool road_init(Road *road, const Map *map) {
	road->ring_size = 0;
	for (int row = 0; row < MAP_MAX; row++) {
		for (int col = 0; col < MAP_MAX; col++) {
			pthread_mutex_init(&road->cells[row][col], NULL);

			const Position position = {row, col};
			road->in_ring[row][col] = row < map->rows && col < map->cols && returns_to_itself(map, position);
			if (road->in_ring[row][col]) road->ring_size++;
		}
	}

	// A célula seguinte de cada célula do anel aponta de volta para ela
	for (int row = 0; row < map->rows; row++) {
		for (int col = 0; col < map->cols; col++) {
			if (!road->in_ring[row][col]) continue;

			const Position next = map_next((Position){row, col}, map->cells[row][col].direction);
			road->previous[next.row][next.col] = (Position){row, col};
		}
	}

	if (road->ring_size < 2) return false;

	// 0: compartilhado entre as threads deste processo
	sem_init(&road->ring_slots, 0, road->ring_size - 1);
	return true;
}

void road_destroy(Road *road) {
	for (int row = 0; row < MAP_MAX; row++) {
		for (int col = 0; col < MAP_MAX; col++) {
			pthread_mutex_destroy(&road->cells[row][col]);
		}
	}

	sem_destroy(&road->ring_slots);
}

void road_enter(Road *road, Position position) {
	pthread_mutex_lock(&road->cells[position.row][position.col]);
}

void road_leave(Road *road, Position position) {
	pthread_mutex_unlock(&road->cells[position.row][position.col]);
}

bool road_try_enter(Road *road, Position position) {
	return pthread_mutex_trylock(&road->cells[position.row][position.col]) == 0;
}

bool road_is_free(Road *road, Position position) {
	pthread_mutex_t *cell = &road->cells[position.row][position.col];
	if (pthread_mutex_trylock(cell) != 0) return false;

	pthread_mutex_unlock(cell);
	return true;
}

bool road_in_ring(const Road *road, Position position) {
	return road->in_ring[position.row][position.col];
}

void road_take_ring_slot(Road *road) {
	sem_wait(&road->ring_slots);
}

void road_give_ring_slot(Road *road) {
	sem_post(&road->ring_slots);
}
