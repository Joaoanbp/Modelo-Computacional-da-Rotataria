#include "core/scenario.h"

#include <stdio.h>
#include <string.h>

static bool fail(const char *message) {
	fprintf(stderr, "Erro no cenário: %s\n", message);
	return false;
}

// Devolve NULL se a chave não existir
static int *find_number(Scenario *scenario, const char *key) {
	if (strcmp(key, "duracao_s") == 0) return &scenario->duration_s;
	if (strcmp(key, "max_veiculos") == 0) return &scenario->max_vehicles;
	if (strcmp(key, "intervalo_min_ms") == 0) return &scenario->interval_min_ms;
	if (strcmp(key, "intervalo_max_ms") == 0) return &scenario->interval_max_ms;
	if (strcmp(key, "velocidade_min") == 0) return &scenario->speed_min;
	if (strcmp(key, "velocidade_max") == 0) return &scenario->speed_max;
	if (strcmp(key, "semente") == 0) return &scenario->seed;
	return NULL;
}

static bool set_text(char *target, int size, const char *value) {
	if (target[0] != '\0') return fail("chave repetida");
	if ((int)strlen(value) >= size) return fail("texto longo demais");

	strcpy(target, value);
	return true;
}

static bool set_number(int *target, const char *value) {
	if (*target != -1) return fail("chave repetida");

	// O caractere extra recusa "12x" e "1.5", e 9 dígitos sempre cabem num int
	int number;
	char extra;
	if (strlen(value) > 9 || sscanf(value, "%d%c", &number, &extra) != 1 || number < 0) {
		return fail("o valor precisa ser um número inteiro, sem sinal e com até 9 dígitos");
	}

	*target = number;
	return true;
}

// Lê uma linha "chave = valor"
static bool read_line(Scenario *scenario, const char *line) {
	char key[32] = "";
	char value[256];
	char extra;
	const int count = sscanf(line, " %31[^ =\t\r\n] = %255s %c", key, value, &extra);

	// Linha vazia ou comentário
	if (count == EOF || key[0] == '#') return true;
	if (count != 2) return fail("esperado chave = valor, sem espaços no valor");

	if (strcmp(key, "nome") == 0) return set_text(scenario->name, sizeof(scenario->name), value);
	if (strcmp(key, "mapa") == 0) return set_text(scenario->map_path, sizeof(scenario->map_path), value);

	int *number = find_number(scenario, key);
	return number ? set_number(number, value) : fail("chave desconhecida");
}

// Uma chave que faltou continua em -1, então cai nas mesmas mensagens
static bool validate(const Scenario *scenario) {
	if (scenario->name[0] == '\0') return fail("falta a chave nome");
	if (scenario->map_path[0] == '\0') return fail("falta a chave mapa");
	if (scenario->duration_s < 1) return fail("duracao_s faltando ou menor que 1");
	if (scenario->max_vehicles < 1) return fail("max_veiculos faltando ou menor que 1");
	if (scenario->interval_min_ms < 1) return fail("intervalo_min_ms faltando ou menor que 1");
	if (scenario->interval_max_ms < scenario->interval_min_ms) return fail("intervalo_max_ms faltando ou menor que intervalo_min_ms");
	if (scenario->speed_min < 1) return fail("velocidade_min faltando ou menor que 1");
	if (scenario->speed_max < scenario->speed_min) return fail("velocidade_max faltando ou menor que velocidade_min");
	if (scenario->seed < 0) return fail("falta a chave semente");
	return true;
}

bool scenario_load(const char *path, Scenario *scenario) {
	FILE *file = fopen(path, "r");
	if (!file) return fail("não foi possível abrir o arquivo");

	*scenario = (Scenario){
		.duration_s = -1,
		.max_vehicles = -1,
		.interval_min_ms = -1,
		.interval_max_ms = -1,
		.speed_min = -1,
		.speed_max = -1,
		.seed = -1,
	};

	char line[512];
	int number = 0;
	bool ok = true;
	while (ok && fgets(line, sizeof(line), file)) {
		number++;
		ok = read_line(scenario, line);
	}

	fclose(file);
	if (!ok) {
		fprintf(stderr, "O erro está em %s, linha %d\n", path, number);
		return false;
	}

	return validate(scenario);
}
