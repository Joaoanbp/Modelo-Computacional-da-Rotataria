#include "core/map.h"
#include "core/scenario.h"
#include "sim/road.h"
#include "sim/vehicle.h"
#include "ui/window.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

static double elapsed_s(const struct timespec *start) {
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (now.tv_sec - start->tv_sec) + (now.tv_nsec - start->tv_nsec) / 1e9;
}

// Interface da janela. A raylib só pode rodar na thread principal
static void show_window(const Map *map, Frame *frame, const struct timespec *start) {
	while (!WindowShouldClose()) {
		frame_set_time(frame, elapsed_s(start));
		window_draw(map, frame);
	}

	CloseWindow();
}

// Interface de texto: uma linha por segundo até todos os veículos saírem
static void show_text(Frame *frame, int vehicle_count, const struct timespec *start) {
	const struct timespec second = {1, 0};
	Snapshot data;

	do {
		nanosleep(&second, NULL);
		frame_set_time(frame, elapsed_s(start));
		data = frame_snapshot(frame);
		printf("%5.1f s | gerados %d | na grade %d | concluídos %d\n", data.seconds, data.generated, data.vehicle_count, data.finished);
	} while (data.finished < vehicle_count);
}

// Até o gerador existir (ROADMAP, etapa 4): alguns veículos por entrada, todos saindo juntos
#define TEST_VEHICLES_PER_ENTRY 2

static bool run_simulation(const Map *map, const Scenario *scenario, bool with_window) {
	if (with_window && !window_open()) return false;

	// Road tem um mutex por célula possível (100x100), grande demais para a pilha
	Road *road = malloc(sizeof *road);
	if (!road) return false;

	road_init(road);
	Frame frame;
	frame_init(&frame);

	const int vehicle_count = TEST_VEHICLES_PER_ENTRY * map->entry_count;
	Vehicle vehicles[TEST_VEHICLES_PER_ENTRY * ACCESS_MAX];
	unsigned int seed = scenario->seed;
	int started = 0;

	struct timespec start;
	clock_gettime(CLOCK_MONOTONIC, &start);

	for (int i = 0; i < vehicle_count; i++) {
		const int speeds = scenario->speed_max - scenario->speed_min + 1;
		vehicles[i] = (Vehicle){
			.id = i + 1,
			.speed = scenario->speed_min + rand_r(&seed) % speeds,
			.entry = i % map->entry_count,
			.exit = rand_r(&seed) % map->exit_count,
			.road = road,
			.frame = &frame,
		};

		if (!vehicle_start(&vehicles[i], map)) break;
		started++;
	}

	if (with_window) {
		show_window(map, &frame, &start);
	} else if (started == vehicle_count) {
		show_text(&frame, vehicle_count, &start);
	}

	// Fechar a janela não interrompe os veículos: a main espera cada um chegar à saída
	for (int i = 0; i < started; i++) {
		vehicle_join(&vehicles[i]);
	}

	const Snapshot data = frame_snapshot(&frame);
	printf("Fim: %d veículos concluídos em %.1f s\n", data.finished, elapsed_s(&start));

	frame_destroy(&frame);
	road_destroy(road);
	free(road);
	return started == vehicle_count;
}

int main(int argc, char *argv[]) {
	bool only_routes = false;
	bool text_only = false;
	const char *path = "config/moderate.ini";

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--rotas") == 0) {
			only_routes = true;
		} else if (strcmp(argv[i], "--texto") == 0) {
			text_only = true;
		} else {
			path = argv[i];
		}
	}

	// Um cenário (.ini) já diz qual mapa usar; um .rmap abre só o mapa
	Scenario scenario;
	const bool has_scenario = ends_with(path, ".ini");
	if (has_scenario) {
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

	if (!has_scenario) {
		fprintf(stderr, "Erro: a simulação precisa de um cenário (.ini); com um .rmap use --rotas\n");
		return 1;
	}

	// Sem tela (WSL, SSH) a raylib fecha o programa com erro, então cai no modo texto
	const bool with_window = !text_only && getenv("DISPLAY");
	if (!run_simulation(&map, &scenario, with_window)) {
		fprintf(stderr, "Erro: não foi possível iniciar a simulação\n");
		return 1;
	}

	return 0;
}
