#include "core/map.hpp"
#include "ui/window.hpp"

#include <raylib.h>

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
	try {
		const auto map = loadMap(argc > 1 ? argv[1] : "maps/demo.rmap");

		// Usa essa constante frame por referência (Frame&) para as threads dos veículos.
		// Cada uma chama add ao entrar, move ou step ao andar e finish ao sair. bem facil para fazer as atualizações na tela
		Frame frame;
		const auto& entry = map.entries.at(0);
		frame.add(1, entry.row, entry.col);
		double lastStep = 0;

		// Não pode ser instanciado na thread, deve ficar na Main Thread
		Window window(map);
		while (window.isOpen()) {
			const double now = GetTime();
			frame.setTime(now);

			if (now - lastStep > 0.25) {
				const auto vehicle = frame.find(1);
				if (map.isRoad(vehicle.row, vehicle.col)) {
					frame.step(1, map.grid[vehicle.row][vehicle.col]);
				}
				lastStep = now;
			}

			window.draw(frame);
		}
	} catch (const exception& error) {
		cerr << "Erro: " << error.what() << '\n';
		return 1;
	}
}
