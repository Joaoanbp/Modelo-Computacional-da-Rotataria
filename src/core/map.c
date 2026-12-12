#include "core/map.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool is_direction(char direction)
{
	return direction != '\0' && strchr("><^v", direction) != NULL;
}

static Position advance(Position position, char direction)
{
	switch (direction) {
	case '>': position.col++; break;
	case '<': position.col--; break;
	case '^': position.row--; break;
	case 'v': position.row++; break;
	}
	return position;
}

static int cell_index(const Map *map, Position position)
{
	return position.row * map->cols + position.col;
}

static Position cell_position(const Map *map, int index)
{
	return (Position){index / map->cols, index % map->cols};
}

const Cell *map_cell(const Map *map, Position position)
{
	if (position.row < 0 || position.row >= map->rows ||
	    position.col < 0 || position.col >= map->cols) {
		return NULL;
	}
	return &map->cells[cell_index(map, position)];
}

static bool is_road(const Map *map, Position position)
{
	const Cell *cell = map_cell(map, position);
	return cell && cell->direction != '.';
}

void map_destroy(Map *map)
{
	for (size_t i = 0; i < map->entry_count; i++) free(map->entries[i].name);
	for (size_t i = 0; i < map->exit_count; i++) free(map->exits[i].name);
	free(map->entries);
	free(map->exits);
	free(map->cells);
	*map = (Map){0};
}

static const char *append_row(Map *map, const char *row)
{
	size_t width = strlen(row);
	if (row[strspn(row, ".><^v")] != '\0') return "caractere inválido na grade";
	if (map->rows > 0 && width != (size_t)map->cols) return "linha da grade com tamanho diferente";
	if (width > INT_MAX || map->rows == INT_MAX || width > (size_t)INT_MAX / (map->rows + 1)) {
		return "grade grande demais";
	}
	size_t new_count = (map->rows + 1) * width;
	if (new_count > SIZE_MAX / sizeof(*map->cells)) return "grade grande demais";
	Cell *cells = realloc(map->cells, new_count * sizeof(*cells));
	if (!cells) return "memória insuficiente para a grade";
	for (size_t col = 0; col < width; col++) {
		cells[map->rows * width + col] = (Cell){.direction = row[col]};
	}
	map->cells = cells;
	map->cols = (int)width;
	map->rows++;
	return NULL;
}

static bool read_coordinate(const char *word, int *coordinate)
{
	char *end;
	errno = 0;
	long value = strtol(word, &end, 10);
	if (errno || end == word || *end || value < 0 || value > INT_MAX) return false;
	*coordinate = (int)value;
	return true;
}

static const char *append_access(Access **list, size_t *count, const char *name, Position position)
{
	for (size_t i = 0; i < *count; i++) {
		if (strcmp((*list)[i].name, name) == 0) return "nome de acesso repetido";
	}
	if (*count >= SIZE_MAX / sizeof(**list)) return "acessos demais";
	char *copy = strdup(name);
	if (!copy) return "memória insuficiente para o acesso";
	Access *updated = realloc(*list, (*count + 1) * sizeof(*updated));
	if (!updated) {
		free(copy);
		return "memória insuficiente para o acesso";
	}
	*list = updated;
	updated[(*count)++] = (Access){copy, position};
	return NULL;
}

static const char *read_directive(Map *map, const char *command, char *rest)
{
	static const char spaces[] = " \t\r\n";
	bool entry = strcmp(command, "entrada") == 0;
	bool exit = strcmp(command, "saida") == 0;
	if (!entry && !exit && strcmp(command, "extra") != 0) return "diretiva desconhecida";

	char *first = strtok_r(NULL, spaces, &rest);
	char *second = strtok_r(NULL, spaces, &rest);
	char *third = strtok_r(NULL, spaces, &rest);
	if (!third || strtok_r(NULL, spaces, &rest)) return "esperados três valores na diretiva";
	Position position;
	if (!read_coordinate(entry || exit ? second : first, &position.row) ||
	    !read_coordinate(entry || exit ? third : second, &position.col)) {
		return "coordenadas inválidas";
	}
	if (!is_road(map, position)) return "posição fora da pista";
	Cell *cell = &map->cells[cell_index(map, position)];
	if (entry || exit) {
		if (cell->is_entry || cell->is_exit) return "dois acessos na mesma célula";
		const char *problem = entry
			? append_access(&map->entries, &map->entry_count, first, position)
			: append_access(&map->exits, &map->exit_count, first, position);
		if (problem) return problem;
		cell->is_entry = entry;
		cell->is_exit = exit;
	} else {
		if (third[1] || !is_direction(third[0])) return "sentido extra inválido";
		if (cell->extra || cell->direction == third[0]) return "bifurcação repetida";
		cell->extra = third[0];
	}
	return NULL;
}

// Cada célula entra na fila uma única vez. As saídas encerram o percurso.
static void search_from(const Map *map, int start, int *previous, int *queue)
{
	int count = map->rows * map->cols;
	for (int i = 0; i < count; i++) previous[i] = -1;
	previous[start] = start;
	queue[0] = start;
	for (int head = 0, tail = 1; head < tail; head++) {
		int current = queue[head];
		const Cell *cell = &map->cells[current];
		if (cell->is_exit) continue;
		Position position = cell_position(map, current);
		const char directions[] = {cell->direction, cell->extra};
		for (size_t i = 0; i < sizeof(directions); i++) {
			if (!directions[i]) continue;
			Position next = advance(position, directions[i]);
			if (!is_road(map, next)) continue;
			int index = cell_index(map, next);
			if (previous[index] >= 0) continue;
			previous[index] = current;
			queue[tail++] = index;
		}
	}
}

static bool validate_map(const Map *map, char error[MAP_ERROR_SIZE])
{
	if (map->rows < 25 || map->cols < 25 || !map->entry_count || !map->exit_count) {
		snprintf(error, MAP_ERROR_SIZE, "a grade precisa ter ao menos 25×25, uma entrada e uma saída");
		return false;
	}
	int count = map->rows * map->cols;
	for (int i = 0; i < count; i++) {
		const Cell *cell = &map->cells[i];
		if (cell->direction == '.') continue;
		Position position = cell_position(map, i);
		if ((!cell->is_exit && !is_road(map, advance(position, cell->direction))) ||
		    (cell->extra && (cell->is_exit || !is_road(map, advance(position, cell->extra))))) {
			snprintf(error, MAP_ERROR_SIZE, "seta sem ligação válida na célula (%d,%d)",
			         position.row, position.col);
			return false;
		}
	}

	int *previous = calloc((size_t)count, sizeof(*previous));
	int *queue = calloc((size_t)count, sizeof(*queue));
	bool valid = previous && queue;
	if (!valid) snprintf(error, MAP_ERROR_SIZE, "memória insuficiente para validar as rotas");
	for (size_t i = 0; valid && i < map->entry_count; i++) {
		search_from(map, cell_index(map, map->entries[i].position), previous, queue);
		for (size_t j = 0; j < map->exit_count; j++) {
			if (previous[cell_index(map, map->exits[j].position)] >= 0) continue;
			snprintf(error, MAP_ERROR_SIZE, "não há rota da entrada %.80s até a saída %.80s",
			         map->entries[i].name, map->exits[j].name);
			valid = false;
			break;
		}
	}
	free(queue);
	free(previous);
	return valid;
}

bool map_load(const char *path, Map *map, char error[MAP_ERROR_SIZE])
{
	*map = (Map){0};
	FILE *file = fopen(path, "r");
	if (!file) {
		snprintf(error, MAP_ERROR_SIZE, "não foi possível abrir o arquivo: %s", strerror(errno));
		return false;
	}

	enum { BEFORE_GRID, IN_GRID, AFTER_GRID } state = BEFORE_GRID;
	char *line = NULL;
	size_t capacity = 0;
	size_t number = 0;
	const char *problem = NULL;
	ssize_t length;
	while ((length = getline(&line, &capacity, file)) >= 0) {
		number++;
		if (memchr(line, '\0', (size_t)length)) {
			problem = "caractere nulo no arquivo";
			break;
		}
		char *comment = strchr(line, '#');
		if (comment) *comment = '\0';
		char *rest;
		char *word = strtok_r(line, " \t\r\n", &rest);
		if (!word) continue;
		if (state == AFTER_GRID) {
			problem = read_directive(map, word, rest);
		} else if (strtok_r(NULL, " \t\r\n", &rest)) {
			problem = "esperado um único valor por linha da grade";
		} else if (state == IN_GRID && strcmp(word, "fim") == 0) {
			state = AFTER_GRID;
		} else if (state == IN_GRID) {
			problem = append_row(map, word);
		} else if (strcmp(word, "grade") == 0) {
			state = IN_GRID;
		} else {
			problem = "esperado o início da grade";
		}
		if (problem) break;
	}
	if (!problem && !feof(file)) problem = "falha ao ler o arquivo";
	if (!problem && state != AFTER_GRID) problem = "faltou delimitar a grade com grade e fim";
	free(line);
	fclose(file);

	if (problem) snprintf(error, MAP_ERROR_SIZE, "linha %zu: %s", number, problem);
	if (!problem && validate_map(map, error)) return true;
	map_destroy(map);
	return false;
}

bool map_find_route(const Map *map, size_t entry, size_t exit, Route *route)
{
	*route = (Route){0};
	if (entry >= map->entry_count || exit >= map->exit_count) return false;
	size_t count = (size_t)map->rows * map->cols;
	int *previous = calloc(count, sizeof(*previous));
	int *queue = calloc(count, sizeof(*queue));
	if (previous && queue) {
		int start = cell_index(map, map->entries[entry].position);
		int end = cell_index(map, map->exits[exit].position);
		search_from(map, start, previous, queue);
		if (previous[end] >= 0) {
			size_t length = 1;
			for (int i = end; i != start; i = previous[i]) length++;
			Position *positions = calloc(length, sizeof(*positions));
			if (positions) {
				for (size_t i = length; i > 0; i--) {
					positions[i - 1] = cell_position(map, end);
					end = previous[end];
				}
				*route = (Route){positions, length};
			}
		}
	}
	free(queue);
	free(previous);
	return route->positions != NULL;
}

void route_destroy(Route *route)
{
	free(route->positions);
	*route = (Route){0};
}
