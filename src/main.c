#include "core/map.h"
#include "ui/window.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char DEFAULT_MAP[] = "maps/rotatoria-df.rmap";

static bool print_routes(const Map *map)
{
	printf("Grade %d×%d | %zu entradas | %zu saídas\n",
	       map->rows, map->cols, map->entry_count, map->exit_count);
	for (size_t i = 0; i < map->entry_count; i++) {
		for (size_t j = 0; j < map->exit_count; j++) {
			Route route;
			if (!map_find_route(map, i, j, &route)) return false;
			printf("%s -> %s (%zu passos):",
			       map->entries[i].name, map->exits[j].name, route.length - 1);
			for (size_t k = 0; k < route.length; k++) {
				Position position = route.positions[k];
				printf(" (%d,%d)", position.row, position.col);
			}
			putchar('\n');
			route_destroy(&route);
		}
	}
	return fflush(stdout) == 0 && !ferror(stdout);
}

static bool run_demo(const Map *map, const Route *route, Frame *frame)
{
	const double step_seconds = 0.25;
	const int id = 1;
	if (!frame_add(frame, id, route->positions[0])) return false;

	double start = GetTime();
	double last_step = 0.0;
	size_t next = 1;
	while (!WindowShouldClose()) {
		double elapsed = GetTime() - start;
		frame_set_time(frame, elapsed);
		if (next <= route->length && elapsed - last_step >= step_seconds) {
			bool updated = next < route->length
				? frame_move(frame, id, route->positions[next])
				: frame_finish(frame, id);
			if (!updated) return false;
			next++;
			last_step = elapsed;
		}
		if (!window_draw(map, frame)) return false;
	}
	return true;
}

static bool show_demo(const Map *map)
{
	if (!getenv("DISPLAY")) {
		fprintf(stderr, "Erro: a janela precisa de uma sessão gráfica. Para listar as rotas, use --rotas.\n");
		return false;
	}
	Route route;
	if (!map_find_route(map, 0, 0, &route)) {
		fprintf(stderr, "Erro: falha ao calcular a rota de demonstração.\n");
		return false;
	}
	Frame frame;
	int status = frame_init(&frame);
	if (status != 0) {
		fprintf(stderr, "Erro ao inicializar o mutex: %s\n", strerror(status));
		route_destroy(&route);
		return false;
	}

	bool ok = window_open();
	if (ok) {
		ok = run_demo(map, &route, &frame);
		CloseWindow();
	}
	if (!ok) fprintf(stderr, "Erro: falha ao exibir a demonstração.\n");
	frame_destroy(&frame);
	route_destroy(&route);
	return ok;
}

int main(int argc, char *argv[])
{
	bool routes = argc > 1 && strcmp(argv[1], "--rotas") == 0;
	int map_argument = routes ? 2 : 1;
	if (argc > map_argument + 1 || (argc > map_argument && argv[map_argument][0] == '-')) {
		fprintf(stderr, "Uso: %s [--rotas] [arquivo.rmap]\n", argv[0]);
		return EXIT_FAILURE;
	}
	const char *path = argc > map_argument ? argv[map_argument] : DEFAULT_MAP;
	Map map;
	char error[MAP_ERROR_SIZE];
	if (!map_load(path, &map, error)) {
		fprintf(stderr, "Erro em %s: %s\n", path, error);
		return EXIT_FAILURE;
	}

	bool ok = routes ? print_routes(&map) : show_demo(&map);
	if (routes && !ok) fprintf(stderr, "Erro: falha ao listar as rotas.\n");
	map_destroy(&map);
	return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
