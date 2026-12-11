#pragma once

#include <mutex>
#include <vector>

using namespace std;

struct VehicleView {
	int id;
	int row;
	int col;
};

struct Snapshot {
	double seconds = 0;
	int generated = 0;
	int finished = 0;
	vector<VehicleView> vehicles;
};

// Pode ser chamado de qualquer thread (por referencia), porque cada função já cuida do mutex
class Frame {
public:
	void add(int id, int row, int col);
	void move(int id, int row, int col);
	void step(int id, char direction); // anda uma célula para '>', '<', '^' ou 'v'
	void finish(int id); // tira o veículo da tela e conta como concluído
	void setTime(double seconds);

	VehicleView find(int id) const;
	Snapshot snapshot() const; // cópia de tudo, para desenhar sem segurar o mutex

private:
	Snapshot data;
	mutable mutex mtx; // mutable porque find e snapshot são const

	int indexOf(int id) const;
};
