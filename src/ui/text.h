#ifndef ROTATORIA_TEXT_H
#define ROTATORIA_TEXT_H

#include "core/map.h"
#include "sim/stats.h"
#include "ui/frame.h"

// Quantas vezes o mesmo snapshot pôs dois veículos na mesma célula (deve ser sempre 0)
int text_count_conflicts(const Snapshot *data);

// Redesenha a grade no terminal, com cores ANSI: entrada em verde, saída em vermelho, veículo pelo id
void text_draw(const Map *map, const char *name, const Snapshot *data, const StatsView *stats, int created, int conflicts);

// Uma linha de estado, para quando a saída não é um terminal (arquivo ou pipe)
void text_line(const Snapshot *data, const StatsView *stats, int created, int conflicts);

#endif
