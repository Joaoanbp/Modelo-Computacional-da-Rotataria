#include "core/map.hpp"

#include <fstream>
#include <stdexcept>

static const string DIRECTIONS = "<>^v";

bool Map::isRoad(int row, int col) const {
	return row >= 0 && row < rows() && col >= 0 && col < cols() && grid[row][col] != '.';
}

static void readGrid(ifstream& file, Map& map) {
	string line;
	while (file >> line) {
		if (line == "fim") return;

		// Só aceita setas e pontos
		if (line.find_first_not_of(DIRECTIONS + ".") != string::npos) {
			throw runtime_error("linha inválida na grade: " + line);
		}

		// Todas as linhas precisam ter o tamanho da primeira
		if (!map.grid.empty() && line.size() != map.grid[0].size()) {
			throw runtime_error("linha da grade com tamanho diferente: " + line);
		}

		map.grid.push_back(line);
	}
	throw runtime_error("a grade não termina com \"fim\"");
}

Map loadMap(const string& path) {
	ifstream file(path);
	if (!file) throw runtime_error("não foi possível abrir " + path);

	Map map;
	string word;
	// Lê o arquivo palavra por palavra até o fim
	while (file >> word) {
		if (word[0] == '#') {
			string comment;
			getline(file, comment);
			continue;
		}

		// Só pode ter um desenho de mapa por arquivo
		if (word == "grade" && map.grid.empty()) {
			readGrid(file, map);
			continue;
		}

		string name;
		int row, col;
		char direction;

		if (word == "entrada" || word == "saida") {
			file >> name >> row >> col;
		} else if (word == "extra") {
			file >> row >> col >> direction;
		} else {
			throw runtime_error("palavra desconhecida no mapa: " + word);
		}

		if (!file) throw runtime_error("valor faltando ou inválido em: " + word + " " + name);

		const string position = to_string(row) + " " + to_string(col);
		if (!map.isRoad(row, col)) throw runtime_error("posição fora da pista: " + word + " " + position);

		if (word == "entrada") {
			map.entries.push_back({name, row, col});
		} else if (word == "saida") {
			map.exits.push_back({name, row, col});
		} else if (DIRECTIONS.find(direction) != string::npos) {
			map.extras.push_back({row, col, direction});
		} else {
			throw runtime_error("sentido inválido: extra " + position + " " + direction);
		}
	}

	if (map.grid.empty()) throw runtime_error("o mapa não tem grade: " + path);
	return map;
}
