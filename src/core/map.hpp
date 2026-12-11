#pragma once

#include <string>
#include <vector>

using namespace std;

// Entrada ou saída da rotatória
struct Access {
	string name;
	int row;
	int col;
};

// Na bifurcação o veículo pode seguir no anel ou sair. Este é o segundo sentido
struct Extra {
	int row;
	int col;
	char direction;
};

struct Map {
	vector<string> grid;
	vector<Access> entries;
	vector<Access> exits;
	vector<Extra> extras;

	int rows() const { return grid.size(); }
	int cols() const { return grid[0].size(); }
	bool isRoad(int row, int col) const;
};

Map loadMap(const string& path);
