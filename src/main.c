#include "core/map.h"
#include "core/scenario.h"
#include "ui/window.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_routes(const Map *map) {
	printf("Grade %dx%d | %d entradas | %d saídas\n", map->rows, map->cols, map->entry_count, map->exit_count);

	for (int i = 0; i < map->entry_count; i++) {
		for (int j = 0; j < map->exit_count; j++) {
			Route route;
			if (!map_find_route(map, i, j, &route)) return;

			printf("%s -> %s (%d passos):", map->entries[i].name, map->exits[j].name, route.length - 1);
			for (int k = 0; k < route.length; k++) {
				printf(" (%d,%d)", route.positions[k].row, route.positions[k].col);
			}

			printf("\n");
			route_destroy(&route);
		}
	}
}

static void print_scenario(const Scenario *scenario) {
	printf("Cenário %s: mapa %s, %d s, até %d veículos, um a cada %d a %d ms, %d a %d células/s, semente %d\n",
		scenario->name, scenario->map_path, scenario->duration_s, scenario->max_vehicles,
		scenario->interval_min_ms, scenario->interval_max_ms, scenario->speed_min, scenario->speed_max, scenario->seed);
}

static bool ends_with(const char *text, const char *suffix) {
	const size_t length = strlen(text);
	const size_t suffix_length = strlen(suffix);
	return length >= suffix_length && strcmp(text + length - suffix_length, suffix) == 0;
}

// Um veículo de exemplo, andando uma célula a cada 0,25 s
static bool show_demo(const Map *map) {
	Route route;
	if (!map_find_route(map, 0, 0, &route)) return false;

	// Não pode ser usada nas threads, deve ficar na Main Thread
	if (!window_open()) {
		route_destroy(&route);
		return false;
	}

	// Cada Thread deve ter acesso a esse frame como referencia (Frame *)
	// Cada uma chama frame_add ao entrar, frame_move ao andar e frame_finish ao sair
	Frame frame;
	frame_init(&frame);
	frame_add(&frame, 1, route.positions[0]);
	double last_step = 0;
	int next = 1;

	while (!WindowShouldClose()) {
		const double now = GetTime();
		frame_set_time(&frame, now);

		if (next <= route.length && now - last_step > 0.25) {
			if (next < route.length) {
				frame_move(&frame, 1, route.positions[next]);
			} else {
				frame_finish(&frame, 1);
			}

			next++;
			last_step = now;
		}

		window_draw(map, &frame);
	}

	CloseWindow();
	frame_destroy(&frame);
	route_destroy(&route);
	return true;
}

int main(int argc, char *argv[]) {
	const bool only_routes = argc > 1 && strcmp(argv[1], "--rotas") == 0;
	const int path_index = only_routes ? 2 : 1;
	const char *path = argc > path_index ? argv[path_index] : "config/moderate.ini";

	// Um cenário (.ini) já diz qual mapa usar; um .rmap abre só o mapa
	Scenario scenario;
	if (ends_with(path, ".ini")) {
		if (!scenario_load(path, &scenario)) return 1;
		print_scenario(&scenario);
		path = scenario.map_path;
	}

	Map map;
	if (!map_load(path, &map)) return 1;

	if (only_routes) {
		print_routes(&map);
		return 0;
	}

	// Sem tela a raylib fecha o programa com erro
	if (!getenv("DISPLAY") || !show_demo(&map)) {
		fprintf(stderr, "Erro: não foi possível abrir a janela, use --rotas para ver no terminal\n");
		return 1;
	}

	return 0;
}
