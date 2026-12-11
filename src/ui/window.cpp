#include "ui/window.hpp"

#include <raylib.h>

#include <algorithm>

static const float CELL = 32;   // tamanho da célula
static const float PANEL = 260; // largura do painel da direita

static Rectangle cellArea(int row, int col) {
	return {col * CELL, row * CELL, CELL - 2, CELL - 2};
}

static Vector2 cellCenter(int row, int col) {
	return {col * CELL + CELL / 2, row * CELL + CELL / 2};
}

static void drawCentered(const char* text, Vector2 center, int size, Color color) {
	DrawText(text, center.x - MeasureText(text, size) / 2, center.y - size / 2, size, color);
}

// Cria um triângulo. na borda, de cada bloco indicando a direção
static void drawArrow(int row, int col, char direction, Color color) {
	const auto center = cellCenter(row, col);

	if (direction == '>') DrawPoly({center.x + 8, center.y}, 3, 6, 0, color);
	if (direction == 'v') DrawPoly({center.x, center.y + 8}, 3, 6, 90, color);
	if (direction == '<') DrawPoly({center.x - 8, center.y}, 3, 6, 180, color);
	if (direction == '^') DrawPoly({center.x, center.y - 8}, 3, 6, 270, color);
}

Window::Window(const Map& map) : map(map) {
	SetTraceLogLevel(LOG_WARNING);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
	InitWindow(1060, 800, "Simulador de rotatória");
	SetWindowMinSize(954, 720);
	SetTextureFilter(GetFontDefault().texture, TEXTURE_FILTER_BILINEAR);
	SetTargetFPS(60);
}

Window::~Window() {
	CloseWindow();
}

bool Window::isOpen() const {
	return !WindowShouldClose();
}

void Window::draw(const Frame& frame) {
	const auto data = frame.snapshot();

	// Ajusta o desenho ao tamanho da janela, sem cortar
	const float zoomX = GetScreenWidth() / (map.cols() * CELL + PANEL);
	const float zoomY = GetScreenHeight() / (map.rows() * CELL);
	Camera2D camera = {};
	camera.zoom = min(zoomX, zoomY);

	BeginDrawing();
	ClearBackground(RAYWHITE);
	BeginMode2D(camera);
	drawMap();
	drawVehicles(data.vehicles);
	drawPanel(data);
	EndMode2D();
	EndDrawing();
}

void Window::drawMap() const {
	for (int row = 0; row < map.rows(); row++) {
		for (int col = 0; col < map.cols(); col++) {
			DrawRectangleRec(cellArea(row, col), map.isRoad(row, col) ? DARKGRAY : LIGHTGRAY);
		}
	}

	for (const auto& entry : map.entries) {
		DrawRectangleRec(cellArea(entry.row, entry.col), DARKGREEN);
	}
	for (const auto& exit : map.exits) {
		DrawRectangleRec(cellArea(exit.row, exit.col), MAROON);
	}

	// Desenha as setas por último, senão o verde e o vermelho cobrem elas
	for (int row = 0; row < map.rows(); row++) {
		for (int col = 0; col < map.cols(); col++) {
			drawArrow(row, col, map.grid[row][col], RAYWHITE);
		}
	}
	for (const auto& extra : map.extras) {
		drawArrow(extra.row, extra.col, extra.direction, ORANGE);
	}
}

void Window::drawVehicles(const vector<VehicleView>& vehicles) const {
	const Color colors[] = {GOLD, SKYBLUE, PINK, BEIGE};

	for (const auto& vehicle : vehicles) {
		DrawRectangleRounded(cellArea(vehicle.row, vehicle.col), 0.4, 8, colors[vehicle.id % 4]);
		drawCentered(TextFormat("%d", vehicle.id), cellCenter(vehicle.row, vehicle.col), 15, BLACK);
	}

	// O veículo cobre a cor da célula, então a borda é desenhada por cima dele.
	for (const auto& entry : map.entries) {
		DrawRectangleLinesEx(cellArea(entry.row, entry.col), 3, DARKGREEN);
	}
	for (const auto& exit : map.exits) {
		DrawRectangleLinesEx(cellArea(exit.row, exit.col), 3, MAROON);
	}
}

void Window::drawPanel(const Snapshot& data) const {
	const float x = map.cols() * CELL + 20;
	const int onGrid = data.vehicles.size();

	DrawText("Rotatória", x, 20, 30, BLACK);
	DrawText(TextFormat("Tempo: %.1f s", data.seconds), x, 80, 20, BLACK);
	DrawText(TextFormat("Gerados: %d", data.generated), x, 110, 20, BLACK);
	DrawText(TextFormat("Na grade: %d", onGrid), x, 140, 20, BLACK);
	DrawText(TextFormat("Concluídos: %d", data.finished), x, 170, 20, BLACK);

	DrawRectangle(x, 230, 20, 20, DARKGREEN);
	DrawText("Entrada", x + 30, 230, 20, BLACK);
	DrawRectangle(x, 260, 20, 20, MAROON);
	DrawText("Saída", x + 30, 260, 20, BLACK);
	DrawPoly({x + 10, 300}, 3, 10, 0, ORANGE);
	DrawText("Bifurcação", x + 30, 290, 20, BLACK);

	DrawRectangleRounded({x, 320, 20, 20}, 0.4, 8, GOLD);
	drawCentered("1", {x + 10, 330}, 15, BLACK);
	DrawText("Veículo (ID)", x + 30, 320, 20, BLACK);

	DrawText("ESC para sair", x, 380, 20, DARKGRAY);
}
