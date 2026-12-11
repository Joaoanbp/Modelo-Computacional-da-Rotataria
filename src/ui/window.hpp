#pragma once

#include "core/map.hpp"
#include "ui/frame.hpp"

#include <vector>

using namespace std;

// *só instancie na thread principal (main)
class Window {
public:
	Window(const Map& map);
	~Window();

	bool isOpen() const;
	void draw(const Frame& frame);

private:
	Map map;

	void drawMap() const;
	void drawVehicles(const vector<VehicleView>& vehicles) const;
	void drawPanel(const Snapshot& data) const;
};
