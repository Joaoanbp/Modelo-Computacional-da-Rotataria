#include "ui/window.h"

#include <raylib.h>

static const float CELL = 32;   // tamanho da célula
static const float PANEL = 260; // largura do painel da direita

static Rectangle cell_area(Position position) {
	return (Rectangle){position.col * CELL, position.row * CELL, CELL - 2, CELL - 2};
}

static Vector2 cell_center(Position position) {
	return (Vector2){position.col * CELL + CELL / 2, position.row * CELL + CELL / 2};
}

static void draw_centered(const char *text, Vector2 center, int size, Color color) {
	DrawText(text, center.x - MeasureText(text, size) / 2, center.y - size / 2, size, color);
}

// Cria um triângulo na borda de cada bloco, indicando a direção
static void draw_arrow(Position position, char direction, Color color) {
	const Vector2 center = cell_center(position);
	switch (direction) {
		case '>': DrawPoly((Vector2){center.x + 8, center.y}, 3, 6, 0, color); break;
		case 'v': DrawPoly((Vector2){center.x, center.y + 8}, 3, 6, 90, color); break;
		case '<': DrawPoly((Vector2){center.x - 8, center.y}, 3, 6, 180, color); break;
		case '^': DrawPoly((Vector2){center.x, center.y - 8}, 3, 6, 270, color); break;
	}
}

bool window_open(void) {
	SetTraceLogLevel(LOG_WARNING);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
	InitWindow(1060, 800, "Simulador de rotatória");
	if (!IsWindowReady()) return false;
	SetWindowMinSize(954, 720);
	SetTextureFilter(GetFontDefault().texture, TEXTURE_FILTER_BILINEAR);
	SetTargetFPS(60);
	return true;
}

static void draw_map(const Map *map) {
	for (int row = 0; row < map->rows; row++) {
		for (int col = 0; col < map->cols; col++) {
			const Position position = {row, col};
			const Cell *cell = map_cell(map, position);
			Color color = cell->direction == '.' ? LIGHTGRAY : DARKGRAY;
			if (cell->is_entry) color = DARKGREEN;
			if (cell->is_exit) color = MAROON;

			DrawRectangleRec(cell_area(position), color);
			draw_arrow(position, cell->direction, RAYWHITE);
			draw_arrow(position, cell->extra, ORANGE);
		}
	}
}

static void draw_vehicles(const Map *map, const Snapshot *data) {
	const Color colors[] = {GOLD, SKYBLUE, PINK, BEIGE};

	for (int i = 0; i < data->vehicle_count; i++) {
		const VehicleView *vehicle = &data->vehicles[i];
		const Rectangle area = cell_area(vehicle->position);
		const Cell *cell = map_cell(map, vehicle->position);
		DrawRectangleRounded(area, 0.4f, 8, colors[vehicle->id % 4]);
		draw_centered(TextFormat("%d", vehicle->id), cell_center(vehicle->position), 15, BLACK);

		// O veículo cobre a cor da célula, então a borda é desenhada por cima dele
		if (cell && cell->is_entry) DrawRectangleLinesEx(area, 3, DARKGREEN);
		if (cell && cell->is_exit) DrawRectangleLinesEx(area, 3, MAROON);
	}
}

static void draw_panel(const Map *map, const Snapshot *data, const StatsView *stats, int created) {
	const float x = map->cols * CELL + 20;
	DrawText("Rotatória", x, 20, 30, BLACK);
	DrawText(TextFormat("Tempo: %.1f s", data->seconds), x, 80, 20, BLACK);
	DrawText(TextFormat("Gerados: %d", created), x, 110, 20, BLACK);
	DrawText(TextFormat("Na grade: %d", data->vehicle_count), x, 140, 20, BLACK);
	DrawText(TextFormat("Concluídos: %d", data->finished), x, 170, 20, BLACK);
	DrawText(TextFormat("Na fila: %d (maior: %d)", stats->queue_total, stats->queue_max), x, 200, 20, BLACK);
	DrawText(TextFormat("Anel: %d/%d vagas", stats->ring_used, stats->ring_slots), x, 230, 20, BLACK);
	DrawText(TextFormat("Viagem média: %.1f s", stats->trip_mean), x, 260, 20, BLACK);
	DrawText(TextFormat("Espera média: %.1f s", stats->wait_mean), x, 290, 20, BLACK);
	DrawText(TextFormat("Espera máxima: %.1f s", stats->wait_max), x, 320, 20, BLACK);

	DrawRectangle(x, 380, 20, 20, DARKGREEN);
	DrawText("Entrada", x + 30, 380, 20, BLACK);
	DrawRectangle(x, 410, 20, 20, MAROON);
	DrawText("Saída", x + 30, 410, 20, BLACK);
	DrawPoly((Vector2){x + 10, 450}, 3, 10, 0, ORANGE);
	DrawText("Bifurcação", x + 30, 440, 20, BLACK);

	DrawRectangleRounded((Rectangle){x, 470, 20, 20}, 0.4f, 8, GOLD);
	draw_centered("1", (Vector2){x + 10, 480}, 15, BLACK);
	DrawText("Veículo (ID)", x + 30, 470, 20, BLACK);

	DrawText("ESC para sair", x, 530, 20, DARKGRAY);
}

void window_draw(const Map *map, Frame *frame, const StatsView *stats, int created) {
	const Snapshot data = frame_snapshot(frame);

	// Ajusta o desenho ao tamanho da janela, sem cortar
	const float zoom_x = GetScreenWidth() / (map->cols * CELL + PANEL);
	const float zoom_y = GetScreenHeight() / (map->rows * CELL);
	const Camera2D camera = {.zoom = zoom_x < zoom_y ? zoom_x : zoom_y};

	BeginDrawing();
	ClearBackground(RAYWHITE);
	BeginMode2D(camera);
	draw_map(map);
	draw_vehicles(map, &data);
	draw_panel(map, &data, stats, created);
	EndMode2D();
	EndDrawing();
}
