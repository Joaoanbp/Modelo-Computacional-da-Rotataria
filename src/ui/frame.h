#ifndef ROTATORIA_FRAME_H
#define ROTATORIA_FRAME_H

#include "core/map.h"

#include <pthread.h>

#define VEHICLES_MAX 500 // máximo de veículos na tela ao mesmo tempo

typedef struct {
	int id;
	Position position;
} VehicleView;

typedef struct {
	double seconds;
	int generated;
	int finished;
	int vehicle_count;
	VehicleView vehicles[VEHICLES_MAX];
} Snapshot;

// Pode ser usado em qualquer thread (Frame *), porque cada função já cuida do mutex
typedef struct {
	pthread_mutex_t mutex;
	Snapshot data;
} Frame;

void frame_init(Frame *frame);
void frame_destroy(Frame *frame);

// Devolvem false se o id for repetido, não existir ou a tela estiver cheia
bool frame_add(Frame *frame, int id, Position position);
bool frame_move(Frame *frame, int id, Position position);
bool frame_finish(Frame *frame, int id);

void frame_set_time(Frame *frame, double seconds);
Snapshot frame_snapshot(Frame *frame);

#endif
