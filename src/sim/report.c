#include "sim/report.h"

#include <stdio.h>

typedef struct {
	double sum;
	double max;
} Summary;

static void add(Summary *summary, double value) {
	summary->sum += value;
	if (value > summary->max) summary->max = value;
}

// O nome vai no fim: o printf alinha por bytes, e letra acentuada ocupa mais de um
static void print_line(const char *name, Summary summary, int count) {
	printf("  média %6.2f s | máximo %6.2f s | %s\n", summary.sum / count, summary.max, name);
}

// Espera total = o que a viagem levou além do mínimo; o que não foi fila nem anel foi célula ocupada no trajeto
static double total_wait_s(const Vehicle *vehicle) {
	const double wait = (vehicle->finished_s - vehicle->created_s) - vehicle->min_trip_s;
	return wait > 0 ? wait : 0;
}

void report_print(const Scenario *scenario, const Map *map, const Stats *stats, const Vehicle *vehicles, int count, double start_s) {
	if (count == 0) {
		printf("Nenhum veículo foi criado\n");
		return;
	}

	Summary trip = {0}, wait = {0}, queue = {0}, ring = {0}, path = {0}, inside = {0};
	double end_s = start_s;

	for (int i = 0; i < count; i++) {
		const Vehicle *vehicle = &vehicles[i];
		const double queue_s = vehicle->entered_s - vehicle->created_s;
		const double wait_s = total_wait_s(vehicle);
		const double path_s = wait_s - queue_s - vehicle->ring_wait_s;

		add(&trip, vehicle->finished_s - vehicle->created_s);
		add(&wait, wait_s);
		add(&queue, queue_s);
		add(&ring, vehicle->ring_wait_s);
		add(&path, path_s > 0 ? path_s : 0);
		add(&inside, vehicle->ring_left_s - vehicle->ring_entered_s);
		if (vehicle->finished_s > end_s) end_s = vehicle->finished_s;
	}

	const double duration_s = end_s - start_s;
	printf("\nResumo do cenário %s: %d veículos em %.1f s, vazão de %.1f veículos/min\n",
		scenario->name, count, duration_s, count / duration_s * 60);
	print_line("viagem (criado → saída)", trip, count);
	print_line("espera total", wait, count);
	print_line("  na fila do acesso", queue, count);
	print_line("  para entrar no anel", ring, count);
	print_line("  célula ocupada no trajeto", path, count);
	print_line("dentro do anel (junção → última célula)", inside, count);

	printf("  fila máxima por acesso:");
	for (int i = 0; i < map->entry_count; i++) {
		printf(" %s %d%s", map->entries[i].name, stats->max_queue[i], i + 1 < map->entry_count ? " |" : "\n");
	}
}

bool report_write_csv(const char *path, const Map *map, const Vehicle *vehicles, int count, double start_s) {
	FILE *file = fopen(path, "w");
	if (!file) {
		fprintf(stderr, "Erro: não foi possível criar %s\n", path);
		return false;
	}

	fprintf(file, "id,entrada,saida,velocidade,criado_s,entrou_s,saiu_s,viagem_s,espera_fila_s,espera_anel_s,espera_total_s,entrou_anel_s,saiu_anel_s,tempo_anel_s\n");
	for (int i = 0; i < count; i++) {
		const Vehicle *vehicle = &vehicles[i];
		fprintf(file, "%d,%s,%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
			vehicle->id, map->entries[vehicle->entry].name, map->exits[vehicle->exit].name, vehicle->speed,
			vehicle->created_s - start_s, vehicle->entered_s - start_s, vehicle->finished_s - start_s,
			vehicle->finished_s - vehicle->created_s, vehicle->entered_s - vehicle->created_s,
			vehicle->ring_wait_s, total_wait_s(vehicle), vehicle->ring_entered_s - start_s,
			vehicle->ring_left_s - start_s, vehicle->ring_left_s - vehicle->ring_entered_s);
	}

	fclose(file);
	return true;
}
