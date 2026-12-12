#include "ui/frame.h"

void frame_init(Frame *frame) {
	frame->data = (Snapshot){0};
	pthread_mutex_init(&frame->mutex, NULL);
}

void frame_destroy(Frame *frame) {
	pthread_mutex_destroy(&frame->mutex);
}

// Acha a posição do veículo na lista, ou -1 se não existir
// *não trava o mutex porque quem chamou já travou, e travar causa deadlock
static int index_of(const Snapshot *data, int id) {
	for (int i = 0; i < data->vehicle_count; i++) {
		if (data->vehicles[i].id == id) return i;
	}

	return -1;
}

// Coloca um veículo novo na tela
bool frame_add(Frame *frame, int id, Position position) {
	pthread_mutex_lock(&frame->mutex);
	Snapshot *data = &frame->data;
	const bool ok = index_of(data, id) == -1 && data->vehicle_count < VEHICLES_MAX;
	if (ok) {
		data->vehicles[data->vehicle_count] = (VehicleView){id, position};
		data->vehicle_count++;
		data->generated++;
	}

	pthread_mutex_unlock(&frame->mutex);
	return ok;
}

// Leva o veículo direto para uma célula
bool frame_move(Frame *frame, int id, Position position) {
	pthread_mutex_lock(&frame->mutex);
	const int index = index_of(&frame->data, id);
	if (index != -1) frame->data.vehicles[index].position = position;
	pthread_mutex_unlock(&frame->mutex);
	return index != -1;
}

// O veículo chegou na saída, sumindo da tela e sendo contado como concluído
bool frame_finish(Frame *frame, int id) {
	pthread_mutex_lock(&frame->mutex);
	Snapshot *data = &frame->data;
	const int index = index_of(data, id);
	if (index != -1) {
		// O último da lista ocupa o lugar de quem saiu
		data->vehicle_count--;
		data->vehicles[index] = data->vehicles[data->vehicle_count];
		data->finished++;
	}

	pthread_mutex_unlock(&frame->mutex);
	return index != -1;
}

// Atualiza o tempo que aparece no painel
void frame_set_time(Frame *frame, double seconds) {
	pthread_mutex_lock(&frame->mutex);
	frame->data.seconds = seconds;
	pthread_mutex_unlock(&frame->mutex);
}

// Copia tudo de uma vez, para a janela desenhar sem travar os veículos
Snapshot frame_snapshot(Frame *frame) {
	pthread_mutex_lock(&frame->mutex);
	const Snapshot copy = frame->data;
	pthread_mutex_unlock(&frame->mutex);
	return copy;
}
