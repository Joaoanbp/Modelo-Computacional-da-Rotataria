#ifndef ROTATORIA_SCENARIO_H
#define ROTATORIA_SCENARIO_H

#include <stdbool.h>

// Parâmetros de um cenário, lidos de config/*.ini
typedef struct {
	char name[32];
	char map_path[256];
	int duration_s;
	int max_vehicles;    // total de veículos gerados no cenário
	int interval_min_ms; // intervalo entre dois veículos gerados
	int interval_max_ms;
	int speed_min; // células por segundo
	int speed_max;
	int seed;
} Scenario;

// Todas as chaves são obrigatórias. Se algo estiver errado, mostra o motivo e a linha no terminal e retorna false
bool scenario_load(const char *path, Scenario *scenario);

#endif
