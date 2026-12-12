# Modelo Computacional da Rotatória

Simulador concorrente de uma rotatória sem semáforo, trabalho final de Programação Concorrente (IDP, 2026/2). O enunciado está em `docs/trabalho-pc-2026-02-1.pdf` e a entrega é até 12/12/2026 às 23:55.

O programa lê e valida o [mapa da rotatória escolhida](docs/rotatoria-df.md), calcula os percursos e pode desenhar a grade numa janela da raylib com um veículo de demonstração. A simulação concorrente está detalhada no [ROADMAP.md](ROADMAP.md).

## Instalação

A instalação usa um compilador C17 com POSIX Threads e foi preparada para Ubuntu 24.04+, Zorin OS e Arch.

```bash
./scripts/setup.sh   # instala compilador, gdb, ncurses e as bibliotecas que a raylib usa
make                 # na primeira vez também baixa e compila a raylib 5.5 em third_party/
```

Use `--rotas` para listar as rotas no terminal. A demonstração gráfica precisa de uma sessão X11 ou XWayland.

## Build

Todo arquivo `.c` colocado dentro de `src/` entra no binário automaticamente.

| Comando | O que faz |
|---|---|
| `make` | compila otimizado em `build/release/rotatoria` |
| `make debug` | compila com `-g3 -O0` em `build/debug/rotatoria` |
| `make tsan` | compila com ThreadSanitizer em `build/tsan/rotatoria` |
| `make run` | simula `config/moderate.ini` na janela da raylib |
| `make run ARGS="--terminal config/light.ini"` | simula no terminal: redesenha a grade com os ids 4 vezes por segundo, com entradas em verde e saídas em vermelho (sem `DISPLAY` o modo terminal é automático; com a saída redirecionada para arquivo, vira uma linha de estado por segundo) |
| `make run ARGS="config/heavy.ini"` | simula outro cenário; o mapa vem da chave `mapa` |
| `make run ARGS="--terminal --csv heavy.csv config/heavy.ini"` | grava também uma linha por veículo em `heavy.csv` |
| `make run ARGS="--rotas"` | valida o cenário e o mapa e imprime um percurso mínimo para cada par de entrada e saída |
| `make run ARGS="--rotas maps/demo.rmap"` | lista os percursos do mapa de demonstração |
| `make deps` | só baixa e compila a raylib |
| `make package MATRICULAS="111 222 333"` | gera o `.zip` de entrega a partir do último commit: `relatorio.pdf` na raiz e o código em `codigo/`, com as matrículas e o MD5 no nome. O mesmo commit gera sempre o mesmo MD5 |
| `make clean` | apaga `build/` |

A raylib é obrigatória para compilar, e o primeiro `make` precisa de internet. O ncurses é opcional: o Makefile define `HAVE_NCURSES` quando ele está instalado, então um arquivo que inclua `<ncurses.h>` deve ficar dentro de `#ifdef HAVE_NCURSES`.

Para caçar data races: `make tsan && setarch -R ./build/tsan/rotatoria --terminal config/light.ini`. O `setarch -R` desliga a aleatorização de endereços; sem ele o ThreadSanitizer do GCC 13 aborta em kernels recentes com "unexpected memory mapping". Avisos cuja pilha passa por `libgallium` ou `libLLVM` vêm do driver de vídeo, não do nosso código.

## Depuração no VS Code

Instale as extensões recomendadas quando o VS Code perguntar. Em "Executar e Depurar", a configuração "Depurar rotatoria" roda `make debug`, pergunta qual cenário simular e passa o caminho dele como único argumento do programa. Se o programa ganhar outros argumentos, ajuste `args` em `.vscode/launch.json`. Para trocar de thread durante a depuração, use o painel "Call Stack".

## Organização

```
config/      cenários: light.ini, moderate.ini, heavy.ini
maps/        mapas da rotatória (.rmap)
src/core/    lógica pura, sem threads: grade, rotas, leitura de mapa e de cenário
src/sim/     concorrência: ocupação das células, veículos, gerador, estatísticas
src/ui/      janela da raylib
docs/        relatório no modelo SBC
scripts/     instalação e empacotamento
```

A camada `core` carrega o mapa e calcula rotas sem depender da interface. A camada `ui` desenha uma cópia do estado de exibição, sincronizado com um mutex POSIX. A camada `sim` controla a ocupação da via: `road.c` tem um mutex por célula (ter o mutex é estar na célula) e `vehicle.c` roda cada veículo numa thread, andando por *lock coupling*: trava a próxima célula, atualiza o `Frame` e só então solta a anterior. O anel são as células que voltam a si mesmas seguindo a seta principal. Um semáforo contador limita o anel a N−1 veículos (N = células do anel), então sempre sobra uma célula livre e a espera circular nunca se fecha. Quem já circula tem preferência: antes de entrar, o veículo espera esvaziar a célula do anel anterior à junção, olhando com `pthread_mutex_trylock`. `generator.c` é a thread que cria os veículos em entradas, saídas, velocidades e intervalos sorteados com a semente do cenário, até `max_veiculos` ou `duracao_s`. Durante a simulação, as duas interfaces (`ui/window.c` e `ui/text.c`) mostram as estatísticas ao vivo, copiadas de uma vez sob o mutex de `stats.c` (`stats_view`), e o modo texto confere a cada quadro que nenhuma célula aparece com dois veículos ("conflitos na tela"). Ao fim, `report.c` imprime o resumo: vazão, viagem e espera (média e máximo), com a espera dividida em fila do acesso, entrada no anel e célula ocupada no trajeto, o tempo dentro do anel (da junção à última célula), e a fila máxima de cada acesso. Espera total = viagem − viagem mínima (passos × tempo de um passo). Cada veículo grava os próprios tempos no seu `Vehicle`, sem mutex, e a `main` só os lê depois do `pthread_join`; só as filas, que várias threads alteram ao mesmo tempo, ficam em `stats.c` com um mutex.

## Como ligar a simulação à janela

`src/main.c` integra o mapa e a interface em três passos.

1. `map_load(path, &map)` carrega e valida a grade, as entradas, as saídas e as bifurcações. Se algo estiver errado, mostra o motivo no terminal e retorna `false`.
2. `map_find_route(&map, entrada, saida, &route)` encontra o percurso pelos índices da entrada e da saída. Libere o resultado com `route_destroy(&route)`.
3. `frame_init(&frame)` inicializa o estado de exibição e `window_open()` abre a janela. A cada quadro, chame `window_draw(&map, &frame)`.

Use as funções de `src/ui/frame.h` para atualizar a exibição.

| Função | Quando chamar |
|---|---|
| `frame_add(&frame, id, position)` | o veículo surgiu numa entrada e soma 1 em "Gerados" |
| `frame_move(&frame, id, position)` | o veículo foi para essa célula |
| `frame_finish(&frame, id)` | o veículo chegou à saída, some da tela e soma 1 em "Concluídos" |
| `frame_set_time(&frame, segundos)` | atualiza o tempo na tela |

`frame_move` e `frame_finish` retornam `false` quando o identificador não está no quadro, e `frame_add` quando ele já existe ou a tela está cheia (`VEHICLES_MAX`, 500 veículos). As funções do `Frame` protegem o estado de exibição com `pthread_mutex_t`. A simulação terá de controlar a ocupação das células e atualizar a tela antes de disponibilizar a célula antiga a outro veículo. Mantenha as chamadas da raylib na thread principal.

## Formato dos arquivos

O leitor do mapa está em `src/core/map.c` e o de cenários em `src/core/scenario.c`. O programa recebe um cenário (`.ini`) ou um mapa (`.rmap`); sem argumento, usa `config/moderate.ini`.

O desenho do mapa fica entre as linhas `grade` e `fim`. Use `#` para comentários, `.` para células fora da via e `> < ^ v` para as células de pista com seus sentidos. Depois de `fim`, declare `entrada NOME linha coluna`, `saida NOME linha coluna` e `extra linha coluna SENTIDO` para indicar um segundo sentido numa bifurcação. As coordenadas começam em 0. O carregamento exige de 25×25 a 100×100 células (`MAP_MAX`) e uma rota contínua de cada entrada até cada saída. Cada saída é uma célula terminal.

Cenário (`config/*.ini`): uma linha `chave = valor` para cada uma das chaves `nome`, `mapa`, `duracao_s`, `max_veiculos`, `intervalo_min_ms`, `intervalo_max_ms`, `velocidade_min`, `velocidade_max` (células por segundo) e `semente`. Todas são obrigatórias e, tirando `nome` e `mapa`, são inteiras. Linhas que começam com `#` são comentários. O programa recusa chave desconhecida ou repetida, valor vazio ou não inteiro, duração, veículos, intervalo ou velocidade menores que 1, mínimo maior que o máximo e semente negativa, e mostra a linha do erro.
