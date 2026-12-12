#ifndef ROTATORIA_WINDOW_H
#define ROTATORIA_WINDOW_H

#include "sim/stats.h"
#include "ui/frame.h"

// Não pode ser usada nas threads, deve ficar na Main Thread
bool window_open(void);
void window_draw(const Map *map, Frame *frame, const StatsView *stats, int created);

#endif
