#include "core/clock.h"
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
#include <unistd.h>

typedef struct {
	const Map *map;
	const Scenario *scenario;
	Road road;
	Frame frame;
	Stats stats;
	Generator generator;
	double start_s;
} Simulation;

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

static void show_window(Simulation *simulation) {
	while (!WindowShouldClose()) {
		int created;
		bool done;
		generator_status(&simulation->generator, &created, &done);
		frame_set_time(&simulation->frame, clock_now_s() - simulation->start_s);

		const StatsView view = stats_view(&simulation->stats, &simulation->road);
		window_draw(simulation->map, &simulation->frame, &view, created);
	}

	CloseWindow();
}

// Mostra a simulação no terminal até todos os veículos saírem
static void show_text(Simulation *simulation) {
	// Num arquivo, escreve só os números, uma vez por segundo
	const bool terminal = isatty(STDOUT_FILENO);
	if (terminal) setvbuf(stdout, NULL, _IOFBF, 1 << 16);

	Snapshot data;
	int created;
	bool done;
	int conflicts = 0;

	do {
		sleep_ms(terminal ? 250 : 1000);
		frame_set_time(&simulation->frame, clock_now_s() - simulation->start_s);
		data = frame_snapshot(&simulation->frame);
		conflicts += text_count_conflicts(&data);
		generator_status(&simulation->generator, &created, &done);

		const StatsView view = stats_view(&simulation->stats, &simulation->road);
		if (terminal) {
			text_draw(simulation->map, simulation->scenario->name, &data, &view, created, conflicts);
		} else {
			text_line(&data, &view, created, conflicts);
		}
	} while (!done || data.finished < created);
}

static bool show_report(const Simulation *simulation, const char *csv_path) {
	const Generator *generator = &simulation->generator;
	report_print(simulation->scenario, simulation->map, &simulation->stats, generator->vehicles, generator->created, simulation->start_s);
	if (!csv_path) return true;
	if (!report_write_csv(csv_path, simulation->map, generator->vehicles, generator->created, simulation->start_s)) return false;

	printf("Uma linha por veículo em %s\n", csv_path);
	return true;
}

static bool run_simulation(const Map *map, const Scenario *scenario, bool with_window, const char *csv_path) {
	Simulation simulation = {.map = map, .scenario = scenario};
	if (!road_init(&simulation.road, map)) {
		fprintf(stderr, "Erro: o mapa não tem anel\n");
		return false;
	}

	const int ring_size = simulation.road.ring_size;
	printf("Anel com %d células: no máximo %d veículos dentro dele\n", ring_size, ring_size - 1);

	// A raylib não pode ser usada nas threads, deve ficar na Main Thread
	if (with_window && !window_open()) {
		road_destroy(&simulation.road);
		return false;
	}

	frame_init(&simulation.frame);
	stats_init(&simulation.stats);
	simulation.start_s = clock_now_s();

	bool ok = generator_start(&simulation.generator, map, scenario, &simulation.road, &simulation.frame, &simulation.stats);
	if (ok) {
		if (with_window) {
			show_window(&simulation);
			generator_stop(&simulation.generator);
			printf("Janela fechada, esperando os veículos que já existem terminarem\n");
		}

		show_text(&simulation);
		generator_join(&simulation.generator);
		ok = show_report(&simulation, csv_path);
		generator_destroy(&simulation.generator);
	}

	stats_destroy(&simulation.stats);
	frame_destroy(&simulation.frame);
	road_destroy(&simulation.road);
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

	// O cenário (.ini) já diz qual mapa usar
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
		fprintf(stderr, "Erro: a simulação precisa de um cenário (.ini), com um .rmap use --rotas\n");
		return 1;
	}

	// Sem tela a raylib fecha o programa com erro, então usa o terminal
	const bool with_window = !terminal_only && getenv("DISPLAY");
	if (!run_simulation(&map, &scenario, with_window, csv_path)) {
		fprintf(stderr, "Erro: não foi possível iniciar a simulação\n");
		return 1;
	}

	return 0;
}
