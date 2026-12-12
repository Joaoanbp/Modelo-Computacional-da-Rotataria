#ifndef ROTATORIA_MAP_H
#define ROTATORIA_MAP_H

#include <stdbool.h>
#include <stddef.h>

enum { MAP_ERROR_SIZE = 256 };

typedef struct {
	int row;
	int col;
} Position;

typedef struct {
	char *name;
	Position position;
} Access;

typedef struct {
	char direction;
	char extra;
	bool is_entry;
	bool is_exit;
} Cell;

typedef struct {
	int rows;
	int cols;
	Cell *cells;
	Access *entries;
	Access *exits;
	size_t entry_count;
	size_t exit_count;
} Map;

typedef struct {
	Position *positions;
	size_t length;
} Route;

bool map_load(const char *path, Map *map, char error[MAP_ERROR_SIZE]);
void map_destroy(Map *map);
const Cell *map_cell(const Map *map, Position position);

// Percurso mínimo, incluindo as células de entrada e saída.
bool map_find_route(const Map *map, size_t entry, size_t exit, Route *route);
void route_destroy(Route *route);

#endif
