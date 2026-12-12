#include "core/map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool fail(const char *message) {
	fprintf(stderr, "Erro no mapa: %s\n", message);
	return false;
}

static bool is_direction(char letter) {
	return letter == '>' || letter == '<' || letter == '^' || letter == 'v';
}

// Anda uma célula na direção da seta
static Position advance(Position position, char direction) {
	switch (direction) {
		case '>': position.col++; break;
		case '<': position.col--; break;
		case '^': position.row--; break;
		case 'v': position.row++; break;
	}

	return position;
}

// Devolve NULL se a posição estiver fora do mapa
const Cell *map_cell(const Map *map, Position position) {
	if (position.row < 0 || position.row >= map->rows) return NULL;
	if (position.col < 0 || position.col >= map->cols) return NULL;
	return &map->cells[position.row][position.col];
}

static bool is_road(const Map *map, Position position) {
	const Cell *cell = map_cell(map, position);
	return cell && cell->direction != '.';
}

// Lê a próxima palavra do arquivo, pulando os comentários
static bool read_word(FILE *file, char word[128]) {
	while (fscanf(file, "%127s", word) == 1) {
		if (word[0] != '#') return true;

		int letter = fgetc(file);
		while (letter != '\n' && letter != EOF) {
			letter = fgetc(file);
		}
	}

	return false;
}

static bool add_row(Map *map, const char *line) {
	const int cols = strlen(line);
	if (map->rows == MAP_MAX || cols > MAP_MAX) return fail("a grade passa de 100x100");

	// Todas as linhas precisam ter o tamanho da primeira
	if (map->rows > 0 && cols != map->cols) return fail("linha da grade com tamanho diferente");

	// Só aceita setas e pontos
	for (int col = 0; col < cols; col++) {
		if (!is_direction(line[col]) && line[col] != '.') return fail("caractere inválido na grade");
		map->cells[map->rows][col].direction = line[col];
	}

	map->cols = cols;
	map->rows++;
	return true;
}

static bool read_access(FILE *file, Map *map, bool is_entry) {
	Access access;
	Position *position = &access.position;
	if (fscanf(file, "%31s %d %d", access.name, &position->row, &position->col) != 3) {
		return fail("valor faltando ou inválido na entrada ou saída");
	}

	if (!is_road(map, *position)) return fail("entrada ou saída fora da pista");

	Cell *cell = &map->cells[position->row][position->col];
	if (cell->is_entry || cell->is_exit) return fail("dois acessos na mesma célula");

	Access *list = is_entry ? map->entries : map->exits;
	int *count = is_entry ? &map->entry_count : &map->exit_count;
	if (*count == ACCESS_MAX) return fail("entradas ou saídas demais");

	for (int i = 0; i < *count; i++) {
		if (strcmp(list[i].name, access.name) == 0) return fail("nome de acesso repetido");
	}

	list[*count] = access;
	(*count)++;
	cell->is_entry = is_entry;
	cell->is_exit = !is_entry;
	return true;
}

static bool read_extra(FILE *file, Map *map) {
	Position position;
	char direction;
	if (fscanf(file, "%d %d %c", &position.row, &position.col, &direction) != 3) {
		return fail("valor faltando ou inválido no extra");
	}

	if (!is_road(map, position)) return fail("extra fora da pista");
	if (!is_direction(direction)) return fail("sentido inválido no extra");

	Cell *cell = &map->cells[position.row][position.col];
	if (cell->extra || cell->direction == direction) return fail("bifurcação repetida");

	cell->extra = direction;
	return true;
}

// Lê o arquivo palavra por palavra até o fim
static bool read_map(FILE *file, Map *map) {
	char word[128] = "";
	if (!read_word(file, word) || strcmp(word, "grade") != 0) return fail("faltou a palavra grade no início");

	while (read_word(file, word) && strcmp(word, "fim") != 0) {
		if (!add_row(map, word)) return false;
	}

	if (strcmp(word, "fim") != 0) return fail("a grade não termina com fim");

	while (read_word(file, word)) {
		bool ok;
		if (strcmp(word, "entrada") == 0) {
			ok = read_access(file, map, true);
		} else if (strcmp(word, "saida") == 0) {
			ok = read_access(file, map, false);
		} else if (strcmp(word, "extra") == 0) {
			ok = read_extra(file, map);
		} else {
			ok = fail("palavra desconhecida");
		}

		if (!ok) return false;
	}

	return true;
}

static bool validate_map(const Map *map) {
	if (map->rows < 25 || map->cols < 25) return fail("a grade precisa ter ao menos 25x25");
	if (map->entry_count == 0 || map->exit_count == 0) return fail("faltou uma entrada ou uma saída");

	// Toda seta precisa apontar para outra célula da pista
	for (int row = 0; row < map->rows; row++) {
		for (int col = 0; col < map->cols; col++) {
			const Position position = {row, col};
			const Cell *cell = &map->cells[row][col];
			if (cell->is_exit && cell->extra) return fail("bifurcação em cima de uma saída");
			if (cell->is_exit || cell->direction == '.') continue;

			if (!is_road(map, advance(position, cell->direction)) || !is_road(map, advance(position, cell->extra))) {
				fprintf(stderr, "Erro no mapa: a seta em (%d,%d) aponta para fora da pista\n", row, col);
				return false;
			}
		}
	}

	// Toda entrada precisa chegar em todas as saídas
	for (int i = 0; i < map->entry_count; i++) {
		for (int j = 0; j < map->exit_count; j++) {
			Route route;
			if (!map_find_route(map, i, j, &route)) {
				fprintf(stderr, "Erro no mapa: não há rota de %s até %s\n", map->entries[i].name, map->exits[j].name);
				return false;
			}

			route_destroy(&route);
		}
	}

	return true;
}

bool map_load(const char *path, Map *map) {
	*map = (Map){0};
	FILE *file = fopen(path, "r");
	if (!file) return fail("não foi possível abrir o arquivo");

	const bool ok = read_map(file, map);
	fclose(file);
	return ok && validate_map(map);
}

// Busca em largura: visita as células vizinhas até não sobrar nenhuma
bool map_find_route(const Map *map, int entry, int exit, Route *route) {
	*route = (Route){0};
	if (entry < 0 || entry >= map->entry_count || exit < 0 || exit >= map->exit_count) return false;

	const Position start = map->entries[entry].position;
	const Position end = map->exits[exit].position;
	Position queue[MAP_MAX * MAP_MAX];
	Position previous[MAP_MAX][MAP_MAX];  // de onde o caminho veio
	int distance[MAP_MAX][MAP_MAX] = {0}; // 0 é célula não visitada
	int count = 1;
	queue[0] = start;
	previous[start.row][start.col] = start;
	distance[start.row][start.col] = 1;

	for (int i = 0; i < count; i++) {
		const Position current = queue[i];
		const Cell *cell = &map->cells[current.row][current.col];
		if (cell->is_exit) continue;

		const char directions[] = {cell->direction, cell->extra};
		for (int j = 0; j < 2; j++) {
			const Position next = advance(current, directions[j]);
			if (!is_road(map, next) || distance[next.row][next.col] > 0) continue;

			previous[next.row][next.col] = current;
			distance[next.row][next.col] = distance[current.row][current.col] + 1;
			queue[count] = next;
			count++;
		}
	}

	const int length = distance[end.row][end.col];
	if (length == 0) return false;

	Position *positions = malloc(length * sizeof(Position));
	if (!positions) return false;

	// Volta da saída até a entrada, preenchendo de trás para frente
	Position position = end;
	for (int i = length - 1; i >= 0; i--) {
		positions[i] = position;
		position = previous[position.row][position.col];
	}

	*route = (Route){positions, length};
	return true;
}

void route_destroy(Route *route) {
	free(route->positions);
	*route = (Route){0};
}
