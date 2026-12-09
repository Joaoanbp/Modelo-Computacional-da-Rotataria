# Modelo Computacional da Rotatória

Simulador concorrente de uma rotatória sem semáforo, trabalho final de Programação Concorrente (IDP, 2026/2). O enunciado está em `docs/trabalho-pc-2026-02-1.pdf` e a entrega é até 12/12/2026 às 23:55.

O repositório tem hoje só a base: build, depuração, um mapa de demonstração e três cenários. O código da simulação ainda não foi escrito; o que falta está no [ROADMAP.md](ROADMAP.md).

## Instalação

Funciona em Ubuntu 24.04+, Zorin OS e Arch. Precisa de `g++` 13 ou mais novo (C++20).

```bash
./scripts/setup.sh   # instala compilador, gdb, ncurses e as bibliotecas que a raylib usa
make deps            # opcional: baixa e compila a raylib 5.5 em third_party/
```

## Build

Todo `.cpp` colocado dentro de `src/` entra no binário automaticamente, sem mexer no Makefile.

| Comando | O que faz |
|---|---|
| `make` | compila otimizado em `build/release/rotatoria` |
| `make debug` | compila com `-g3 -O0` em `build/debug/rotatoria` |
| `make tsan` | compila com ThreadSanitizer em `build/tsan/rotatoria` |
| `make run ARGS="config/light.ini"` | compila e executa com os argumentos dados |
| `make deps` | baixa e compila a raylib |
| `make package MATRICULAS="111 222 333"` | gera o `.zip` de entrega com o MD5 no nome |
| `make clean` | apaga `build/` |

Enquanto `src/` estiver vazio, `make` avisa que não há código e para.

O Makefile define `HAVE_NCURSES` quando o ncurses de desenvolvimento está instalado e `HAVE_RAYLIB` depois de `make deps`, já com as flags de link. Um arquivo que inclua `<ncurses.h>` ou `<raylib.h>` deve ficar dentro de `#ifdef` da macro correspondente, para o projeto compilar também em máquinas sem a biblioteca.

Para caçar data races: `make tsan && setarch -R ./build/tsan/rotatoria config/heavy.ini`. O `setarch -R` desliga a aleatorização de endereços; sem ele o ThreadSanitizer do GCC 13 aborta em kernels recentes com "unexpected memory mapping".

## Depuração no VS Code

Instale as extensões recomendadas quando o VS Code perguntar. Em "Executar e Depurar", a configuração "Depurar rotatoria" roda `make debug`, pergunta qual cenário usar e passa o caminho dele como único argumento do programa. Se o programa ganhar outros argumentos, ajuste `args` em `.vscode/launch.json`. Para trocar de thread durante a depuração, use o painel "Call Stack".

## Organização

```
config/      cenários: light.ini, moderate.ini, heavy.ini
maps/        mapas da rotatória (.rmap)
src/core/    lógica pura, sem threads: grade, rotas, leitura de mapa e de cenário
src/sim/     concorrência: ocupação das células, veículos, gerador, estatísticas
src/ui/      interfaces: texto, ncurses, raylib
docs/        relatório no modelo SBC
scripts/     instalação e empacotamento
```

A divisão de `src/` é uma sugestão. A ideia é `core` não depender de `sim` nem de `ui`, e `ui` só ler o estado, sem controlar a sincronização.

## Formato dos arquivos

Os dois formatos são propostas; os leitores ainda precisam ser escritos.

Mapa (`maps/demo.rmap`): `.` é fora da via e `> < ^ v` são pista com o sentido permitido. Depois da grade vêm `entrada NOME linha coluna`, `saida NOME linha coluna` e `extra linha coluna SENTIDO`, que libera um segundo sentido numa célula de bifurcação (seguir no anel ou sair). Linhas e colunas começam em 0.

Cenário (`config/*.ini`): `nome`, `mapa`, `duracao_s`, `max_veiculos`, `intervalo_min_ms`, `intervalo_max_ms`, `velocidade_min`, `velocidade_max` (células por segundo) e `semente`.
