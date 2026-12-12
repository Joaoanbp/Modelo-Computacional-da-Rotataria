#ifndef ROTATORIA_FRAME_H
#define ROTATORIA_FRAME_H

#include "core/map.h"

#include <pthread.h>

typedef struct {
	int id;
	Position position;
} VehicleView;

typedef struct {
	double seconds;
	size_t generated;
	size_t finished;
	size_t vehicle_count;
	VehicleView *vehicles;
} Snapshot;

typedef struct {
	pthread_mutex_t mutex;
	Snapshot data;
} Frame;

int frame_init(Frame *frame);
void frame_destroy(Frame *frame);

bool frame_add(Frame *frame, int id, Position position);
bool frame_move(Frame *frame, int id, Position position);
bool frame_finish(Frame *frame, int id);
void frame_set_time(Frame *frame, double seconds);

// A cópia pertence ao chamador e pode ser desenhada sem segurar o mutex.
bool frame_snapshot(Frame *frame, Snapshot *snapshot);
void snapshot_destroy(Snapshot *snapshot);

#endif
