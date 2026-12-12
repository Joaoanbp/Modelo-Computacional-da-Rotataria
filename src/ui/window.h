#ifndef ROTATORIA_WINDOW_H
#define ROTATORIA_WINDOW_H

#include "ui/frame.h"

// As chamadas da raylib devem rodar na thread principal.
bool window_open(void);
bool window_draw(const Map *map, Frame *frame);

#endif
