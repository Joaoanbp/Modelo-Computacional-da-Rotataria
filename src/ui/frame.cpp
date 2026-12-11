#include "ui/frame.hpp"

#include <stdexcept>
#include <string>

// Coloca um veículo novo na tela
void Frame::add(int id, int row, int col) {
	lock_guard lock(mtx);
	data.vehicles.push_back({id, row, col});
	data.generated++;
}

// Leva o veículo direto para uma célula
void Frame::move(int id, int row, int col) {
	lock_guard lock(mtx);
	auto& vehicle = data.vehicles[indexOf(id)];
	vehicle.row = row;
	vehicle.col = col;
}

// Anda uma célula na direção da seta
void Frame::step(int id, char direction) {
	lock_guard lock(mtx);
	auto& vehicle = data.vehicles[indexOf(id)];
	if (direction == '>') vehicle.col++;
	if (direction == '<') vehicle.col--;
	if (direction == 'v') vehicle.row++;
	if (direction == '^') vehicle.row--;
}

// O veículo chegou na saída, sumindo da tela e sendo contado como concluído
void Frame::finish(int id) {
	lock_guard lock(mtx);
	data.vehicles.erase(data.vehicles.begin() + indexOf(id));
	data.finished++;
}

// Atualiza o tempo que aparece no painel
void Frame::setTime(double seconds) {
	lock_guard lock(mtx);
	data.seconds = seconds;
}

// Procura um veículo pelo id e devolve uma cópia, mudar ela não muda a tela
VehicleView Frame::find(int id) const {
	lock_guard lock(mtx);
	return data.vehicles[indexOf(id)];
}

// Copia tudo de uma vez, para a janela desenhar sem travar os veículos
Snapshot Frame::snapshot() const {
	lock_guard lock(mtx);
	return data;
}

// Acha a posição do veículo na lista
// *não trava o mutex porque quem chamou já travou, e travar causa deadlock
int Frame::indexOf(int id) const {
	for (int i = 0; i < (int)data.vehicles.size(); i++) {
		if (data.vehicles[i].id == id) return i;
	}
  
	throw runtime_error("veículo não está na tela: " + to_string(id));
}
