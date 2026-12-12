#ifndef ROTATORIA_REPORT_H
#define ROTATORIA_REPORT_H

#include "core/map.h"
#include "core/scenario.h"
#include "sim/stats.h"
#include "sim/vehicle.h"

// Só depois do join de todas as threads: lê os veículos e as filas sem mutex
void report_print(const Scenario *scenario, const Map *map, const Stats *stats, const Vehicle *vehicles, int count, double start_s);

// Uma linha por veículo, tempos em segundos desde o início da simulação
bool report_write_csv(const char *path, const Map *map, const Vehicle *vehicles, int count, double start_s);

#endif
