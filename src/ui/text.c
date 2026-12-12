#include "ui/text.h"

#include <stdio.h>
#include <string.h>

#define RESET "\033[0m"
#define CLEAR "\033[H\033[J" // cursor no canto e apaga a tela

// id do veículo em cada célula, 0 se vazia. Só a thread principal usa
static int grid[MAP_MAX][MAP_MAX];

static int fill_grid(const Snapshot *data) {
	int conflicts = 0;
	memset(grid, 0, sizeof grid);

	for (int i = 0; i < data->vehicle_count; i++) {
		const Position position = data->vehicles[i].position;
		if (grid[position.row][position.col]) conflicts++;
		grid[position.row][position.col] = data->vehicles[i].id;
	}

	return conflicts;
}

int text_count_conflicts(const Snapshot *data) {
	return fill_grid(data);
}

// Cada célula ocupa 3 colunas do terminal, para caber o id. Fundo: pista cinza, entrada verde, saída vermelha
static void print_cell(const Cell *cell, int id) {
	if (cell->direction == '.') {
		printf("   ");
		return;
	}

	const char *background = cell->is_entry ? "42" : cell->is_exit ? "41" : "100";
	if (id) {
		// As mesmas 4 cores da janela (GOLD, SKYBLUE, PINK, BEIGE), na paleta de 256 cores do terminal.
		// Na janela a entrada e a saída viram borda; aqui o id fica verde ou vermelho
		static const int colors[] = {220, 117, 218, 223};
		const char *text = cell->is_entry ? "32" : cell->is_exit ? "31" : "30";
		printf("\033[48;5;%d;1;%sm%3d" RESET, colors[id % 4], text, id % 1000);
	} else {
		printf("\033[%s;37m %c " RESET, background, cell->direction);
	}
}

void text_draw(const Map *map, const char *name, const Snapshot *data, const StatsView *stats, int created, int conflicts) {
	fill_grid(data);
	printf(CLEAR "Rotatória, cenário %s | tempo %.1f s\n\n", name, data->seconds);

	for (int row = 0; row < map->rows; row++) {
		for (int col = 0; col < map->cols; col++) {
			print_cell(&map->cells[row][col], grid[row][col]);
		}

		printf("\n");
	}

	printf("\n\033[100m   " RESET " pista  \033[42m   " RESET " entrada  \033[41m   " RESET " saída  \033[48;5;220;1;30m 12" RESET " veículo (id)  > < ^ v sentido\n\n");
	text_line(data, stats, created, conflicts);

	// A saída do terminal é guardada em bloco: manda a tela inteira de uma vez, sem piscar
	fflush(stdout);
}

void text_line(const Snapshot *data, const StatsView *stats, int created, int conflicts) {
	printf("%5.1f s | criados %d | na fila %d (maior fila de um acesso %d) | na grade %d | anel %d/%d | concluídos %d\n",
		data->seconds, created, stats->queue_total, stats->queue_max, data->vehicle_count,
		stats->ring_used, stats->ring_slots, stats->finished);
	printf("        viagem média %.1f s (máx. %.1f) | espera média %.1f s (máx. %.1f) | conflitos na tela %d\n",
		stats->trip_mean, stats->trip_max, stats->wait_mean, stats->wait_max, conflicts);
}
