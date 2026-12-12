#include "ui/frame.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int frame_init(Frame *frame)
{
	frame->data = (Snapshot){0};
	return pthread_mutex_init(&frame->mutex, NULL);
}

void snapshot_destroy(Snapshot *snapshot)
{
	free(snapshot->vehicles);
	*snapshot = (Snapshot){0};
}

void frame_destroy(Frame *frame)
{
	snapshot_destroy(&frame->data);
	pthread_mutex_destroy(&frame->mutex);
}

// Quem chama já possui o mutex.
static size_t vehicle_index(const Snapshot *data, int id)
{
	size_t i = 0;
	while (i < data->vehicle_count && data->vehicles[i].id != id) i++;
	return i;
}

bool frame_add(Frame *frame, int id, Position position)
{
	pthread_mutex_lock(&frame->mutex);
	Snapshot *data = &frame->data;
	size_t count = data->vehicle_count;
	bool added = false;
	if (vehicle_index(data, id) == count && count < SIZE_MAX / sizeof(*data->vehicles)) {
		VehicleView *vehicles = realloc(data->vehicles, (count + 1) * sizeof(*vehicles));
		if (vehicles) {
			vehicles[count] = (VehicleView){id, position};
			data->vehicles = vehicles;
			data->vehicle_count++;
			data->generated++;
			added = true;
		}
	}
	pthread_mutex_unlock(&frame->mutex);
	return added;
}

bool frame_move(Frame *frame, int id, Position position)
{
	pthread_mutex_lock(&frame->mutex);
	Snapshot *data = &frame->data;
	size_t i = vehicle_index(data, id);
	bool found = i < data->vehicle_count;
	if (found) data->vehicles[i].position = position;
	pthread_mutex_unlock(&frame->mutex);
	return found;
}

bool frame_finish(Frame *frame, int id)
{
	pthread_mutex_lock(&frame->mutex);
	Snapshot *data = &frame->data;
	size_t i = vehicle_index(data, id);
	bool found = i < data->vehicle_count;
	if (found) {
		data->vehicle_count--;
		size_t remaining = data->vehicle_count - i;
		memmove(&data->vehicles[i], &data->vehicles[i + 1], remaining * sizeof(*data->vehicles));
		data->finished++;
	}
	pthread_mutex_unlock(&frame->mutex);
	return found;
}

void frame_set_time(Frame *frame, double seconds)
{
	pthread_mutex_lock(&frame->mutex);
	frame->data.seconds = seconds;
	pthread_mutex_unlock(&frame->mutex);
}

bool frame_snapshot(Frame *frame, Snapshot *snapshot)
{
	pthread_mutex_lock(&frame->mutex);
	Snapshot copy = frame->data;
	copy.vehicles = NULL;
	if (copy.vehicle_count) {
		size_t bytes = copy.vehicle_count * sizeof(*copy.vehicles);
		copy.vehicles = malloc(bytes);
		if (copy.vehicles) memcpy(copy.vehicles, frame->data.vehicles, bytes);
	}
	pthread_mutex_unlock(&frame->mutex);
	if (copy.vehicle_count && !copy.vehicles) return false;
	*snapshot = copy;
	return true;
}
