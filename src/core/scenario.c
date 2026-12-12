#include "core/scenario.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Mesma ordem das chaves em KEYS
enum {
	KEY_NAME,
	KEY_MAP,
	KEY_DURATION,
	KEY_MAX_VEHICLES,
	KEY_INTERVAL_MIN,
	KEY_INTERVAL_MAX,
	KEY_SPEED_MIN,
	KEY_SPEED_MAX,
	KEY_SEED,
	KEY_COUNT
};

static const char *const KEYS[KEY_COUNT] = {
	"nome", "mapa", "duracao_s", "max_veiculos", "intervalo_min_ms",
	"intervalo_max_ms", "velocidade_min", "velocidade_max", "semente",
};

// line 0 quando o erro não é de uma linha específica
static bool fail(const char *path, int line, const char *format, ...) {
	fprintf(stderr, "Erro no cenário %s", path);
	if (line > 0) fprintf(stderr, ", linha %d", line);
	fprintf(stderr, ": ");

	va_list args;
	va_start(args, format);
	vfprintf(stderr, format, args);
	va_end(args);

	fprintf(stderr, "\n");
	return false;
}

// Tira os espaços do começo e do fim
static char *trim(char *text) {
	while (isspace((unsigned char)*text)) text++;

	char *end = text + strlen(text);
	while (end > text && isspace((unsigned char)end[-1])) end--;
	*end = '\0';
	return text;
}

// Recusa sobra depois do número: "12x" e "1.5" não passam
static bool parse_int(const char *text, int *value) {
	char *end;
	errno = 0;
	const long number = strtol(text, &end, 10);
	if (end == text || *end != '\0' || errno == ERANGE) return false;
	if (number < INT_MIN || number > INT_MAX) return false;

	*value = (int)number;
	return true;
}

static bool copy_text(char *target, size_t size, const char *text) {
	if (strlen(text) >= size) return false;
	strcpy(target, text);
	return true;
}

// Lê uma linha "chave = valor". Devolve NULL se deu certo, senão o motivo
static const char *read_pair(Scenario *scenario, bool seen[KEY_COUNT], char *text) {
	char *equals = strchr(text, '=');
	if (!equals) return "esperado \"chave = valor\"";

	*equals = '\0';
	const char *key = trim(text);
	const char *value = trim(equals + 1);

	int index = 0;
	while (index < KEY_COUNT && strcmp(KEYS[index], key) != 0) index++;

	if (index == KEY_COUNT) return "chave desconhecida";
	if (seen[index]) return "chave repetida";
	if (*value == '\0') return "valor vazio";
	seen[index] = true;

	if (index == KEY_NAME) {
		return copy_text(scenario->name, sizeof scenario->name, value) ? NULL : "nome longo demais";
	}

	if (index == KEY_MAP) {
		return copy_text(scenario->map_path, sizeof scenario->map_path, value) ? NULL : "caminho do mapa longo demais";
	}

	// Da duração em diante, todas as chaves são números inteiros, na ordem do enum
	int *numbers[] = {
		&scenario->duration_s, &scenario->max_vehicles, &scenario->interval_min_ms,
		&scenario->interval_max_ms, &scenario->speed_min, &scenario->speed_max, &scenario->seed,
	};

	return parse_int(value, numbers[index - KEY_DURATION]) ? NULL : "o valor precisa ser um número inteiro";
}

// Confere os valores entre si, depois que todas as chaves foram lidas
static const char *validate(const Scenario *scenario) {
	if (scenario->duration_s <= 0) return "duracao_s precisa ser maior que 0";
	if (scenario->max_vehicles <= 0) return "max_veiculos precisa ser maior que 0";
	if (scenario->interval_min_ms <= 0) return "intervalo_min_ms precisa ser maior que 0";
	if (scenario->interval_min_ms > scenario->interval_max_ms) return "intervalo_min_ms maior que intervalo_max_ms";
	if (scenario->speed_min <= 0) return "velocidade_min precisa ser maior que 0";
	if (scenario->speed_min > scenario->speed_max) return "velocidade_min maior que velocidade_max";
	if (scenario->seed < 0) return "semente não pode ser negativa";
	return NULL;
}

bool scenario_load(const char *path, Scenario *scenario) {
	FILE *file = fopen(path, "r");
	if (!file) return fail(path, 0, "não foi possível abrir o arquivo");

	*scenario = (Scenario){0};
	bool seen[KEY_COUNT] = {false};
	char buffer[512];
	int line = 0;

	while (fgets(buffer, sizeof buffer, file)) {
		line++;
		if (!strchr(buffer, '\n') && !feof(file)) {
			fclose(file);
			return fail(path, line, "linha longa demais");
		}

		char *text = trim(buffer);
		if (*text == '\0' || *text == '#') continue;

		const char *error = read_pair(scenario, seen, text);
		if (error) {
			fclose(file);
			return fail(path, line, "%s", error);
		}
	}

	fclose(file);

	for (int i = 0; i < KEY_COUNT; i++) {
		if (!seen[i]) return fail(path, 0, "falta a chave %s", KEYS[i]);
	}

	const char *error = validate(scenario);
	return error ? fail(path, 0, "%s", error) : true;
}
