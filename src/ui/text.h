#ifndef ROTATORIA_TEXT_H
#define ROTATORIA_TEXT_H

#include "core/map.h"
#include "sim/stats.h"
#include "ui/frame.h"

// Conta os veículos que estão na mesma célula de outro, deve ser sempre 0
int text_count_conflicts(const Snapshot *data);

// Desenha a grade e os números no terminal
void text_draw(const Map *map, const char *name, const Snapshot *data, const StatsView *stats, int created, int conflicts);

// Só os números, para quando a saída vai para um arquivo
void text_line(const Snapshot *data, const StatsView *stats, int created, int conflicts);

#endif
