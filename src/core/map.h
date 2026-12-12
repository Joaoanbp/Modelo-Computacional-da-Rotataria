#ifndef ROTATORIA_MAP_H
#define ROTATORIA_MAP_H

#include <stdbool.h>

#define MAP_MAX 100   // máximo de linhas e de colunas
#define ACCESS_MAX 20 // máximo de entradas e de saídas

typedef struct {
	int row;
	int col;
} Position;

// Entrada ou saída da rotatória
typedef struct {
	char name[32];
	Position position;
} Access;

typedef struct {
	char direction;
	char extra; // na bifurcação, o segundo sentido que o veículo pode seguir
	bool is_entry;
	bool is_exit;
} Cell;

typedef struct {
	int rows;
	int cols;
	Cell cells[MAP_MAX][MAP_MAX];
	Access entries[ACCESS_MAX];
	Access exits[ACCESS_MAX];
	int entry_count;
	int exit_count;
} Map;

typedef struct {
	Position *positions;
	int length;
} Route;

bool map_load(const char *path, Map *map);
const Cell *map_cell(const Map *map, Position position);

// A célula vizinha na direção da seta
Position map_next(Position position, char direction);

// Caminho mais curto, libere com route_destroy
bool map_find_route(const Map *map, int entry, int exit, Route *route);
void route_destroy(Route *route);

#endif
