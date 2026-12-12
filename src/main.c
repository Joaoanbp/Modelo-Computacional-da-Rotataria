#include "core/map.h"
#include "core/scenario.h"
#include "sim/generator.h"
#include "sim/report.h"
#include "sim/road.h"
#include "sim/stats.h"
#include "ui/text.h"
#include "ui/window.h"

#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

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
static void show_window(const Map *map, Frame *frame, Stats *stats, Road *road, const struct timespec *start) {
	while (!WindowShouldClose()) {
		frame_set_time(frame, elapsed_s(start));
		const StatsView view = stats_view(stats, road);
		window_draw(map, frame, &view);
	}

	CloseWindow();
}

// Interface no terminal até o gerador acabar e todos os veículos saírem.
// No terminal redesenha a grade 4 vezes por segundo; num arquivo, uma linha de estado por segundo
static void show_text(const Map *map, const Scenario *scenario, Frame *frame, Generator *generator, Stats *stats, Road *road, const struct timespec *start) {
	const bool terminal = isatty(STDOUT_FILENO);
	const struct timespec pause = terminal ? (struct timespec){0, 250000000L} : (struct timespec){1, 0};
	if (terminal) setvbuf(stdout, NULL, _IOFBF, 1 << 16);

	Snapshot data;
	int created;
	bool done;
	int conflicts = 0;

	do {
		nanosleep(&pause, NULL);
		frame_set_time(frame, elapsed_s(start));
		data = frame_snapshot(frame);
		const StatsView view = stats_view(stats, road);
		generator_status(generator, &created, &done);
		conflicts += text_count_conflicts(&data);

		if (terminal) {
			text_draw(map, scenario->name, &data, &view, created, conflicts);
		} else {
			text_line(&data, &view, created, conflicts);
		}
	} while (!done || data.finished < created);

	if (terminal) setvbuf(stdout, NULL, _IOLBF, 0);
}

static bool run_simulation(const Map *map, const Scenario *scenario, bool with_window, const char *csv_path) {
	// Road tem um mutex por célula possível (100x100), grande demais para a pilha
	Road *road = malloc(sizeof *road);
	if (!road) return false;

	if (!road_init(road, map)) {
		fprintf(stderr, "Erro: o mapa não tem anel\n");
		free(road);
		return false;
	}

	printf("Anel com %d células: no máximo %d veículos dentro dele\n", road->ring_size, road->ring_size - 1);

	if (with_window && !window_open()) {
		road_destroy(road);
		free(road);
		return false;
	}

	Frame frame;
	frame_init(&frame);
	Stats stats;
	stats_init(&stats);
	struct timespec start;
	clock_gettime(CLOCK_MONOTONIC, &start);
	const double start_s = start.tv_sec + start.tv_nsec / 1e9; // mesmo relógio de clock_now_s

	Generator generator;
	bool ok = generator_start(&generator, map, scenario, road, &frame, &stats);
	if (ok) {
		if (with_window) {
			show_window(map, &frame, &stats, road, &start);
			// Fechar a janela para o gerador; os veículos que já existem terminam o percurso
			generator_stop(&generator);
		} else {
			show_text(map, scenario, &frame, &generator, &stats, road, &start);
		}

		// Depois deste join nenhuma thread escreve mais: o resumo lê tudo sem mutex
		generator_join(&generator);
		report_print(scenario, map, &stats, generator.vehicles, generator.created, start_s);
		if (csv_path) {
			ok = report_write_csv(csv_path, map, generator.vehicles, generator.created, start_s);
			if (ok) printf("Uma linha por veículo em %s\n", csv_path);
		}

		generator_destroy(&generator);
	}

	stats_destroy(&stats);
	frame_destroy(&frame);
	road_destroy(road);
	free(road);
	return ok;
}

int main(int argc, char *argv[]) {
	bool only_routes = false;
	bool terminal_only = false;
	const char *csv_path = NULL;
	const char *path = "config/moderate.ini";

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--rotas") == 0) {
			only_routes = true;
		} else if (strcmp(argv[i], "--terminal") == 0) {
			terminal_only = true;
		} else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc) {
			i++;
			csv_path = argv[i];
		} else if (strncmp(argv[i], "--", 2) == 0) {
			fprintf(stderr, "Erro: opção desconhecida %s (use --rotas, --terminal ou --csv ARQUIVO)\n", argv[i]);
			return 1;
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

	// Sem tela (WSL, SSH) a raylib fecha o programa com erro, então cai no modo terminal
	const bool with_window = !terminal_only && getenv("DISPLAY");
	if (!run_simulation(&map, &scenario, with_window, csv_path)) {
		fprintf(stderr, "Erro: não foi possível iniciar a simulação\n");
		return 1;
	}

	return 0;
}
