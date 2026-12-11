# Modelo Computacional da Rotatória

Simulador concorrente de uma rotatória sem semáforo, trabalho final de Programação Concorrente (IDP, 2026/2). O enunciado está em `docs/trabalho-pc-2026-02-1.pdf` e a entrega é até 12/12/2026 às 23:55.

Hoje o programa lê um mapa e o desenha numa janela da raylib, com um veículo de exemplo dando voltas no anel. A simulação (threads, rotas, filas, gerador) ainda não foi escrita; o que falta está no [ROADMAP.md](ROADMAP.md).

## Instalação

Funciona em Ubuntu 24.04+, Zorin OS e Arch. Precisa de `g++` 13 ou mais novo (C++20).

```bash
./scripts/setup.sh   # instala compilador, gdb, ncurses e as bibliotecas que a raylib usa
make                 # na primeira vez também baixa e compila a raylib 5.5 em third_party/
```

O programa abre uma janela, então precisa de sessão gráfica; sem ela (SSH, por exemplo) a raylib encerra com falha de segmentação.

## Build

Todo `.cpp` colocado dentro de `src/` entra no binário automaticamente, sem mexer no Makefile.

| Comando | O que faz |
|---|---|
| `make` | compila otimizado em `build/release/rotatoria` |
| `make debug` | compila com `-g3 -O0` em `build/debug/rotatoria` |
| `make tsan` | compila com ThreadSanitizer em `build/tsan/rotatoria` |
| `make run ARGS="maps/demo.rmap"` | compila e executa com os argumentos dados |
| `make deps` | só baixa e compila a raylib |
| `make package MATRICULAS="111 222 333"` | gera o `.zip` de entrega com o MD5 no nome |
| `make clean` | apaga `build/` |

A raylib é obrigatória para compilar, e o primeiro `make` precisa de internet. O ncurses é opcional: o Makefile define `HAVE_NCURSES` quando ele está instalado, então um arquivo que inclua `<ncurses.h>` deve ficar dentro de `#ifdef HAVE_NCURSES`.

Para caçar data races: `make tsan && setarch -R ./build/tsan/rotatoria`. O `setarch -R` desliga a aleatorização de endereços; sem ele o ThreadSanitizer do GCC 13 aborta em kernels recentes com "unexpected memory mapping". Avisos cuja pilha passa por `libgallium` ou `libLLVM` vêm do driver de vídeo, não do nosso código.

## Depuração no VS Code

Instale as extensões recomendadas quando o VS Code perguntar. Em "Executar e Depurar", a configuração "Depurar rotatoria" roda `make debug`, pergunta qual mapa abrir e passa o caminho dele como único argumento do programa. Se o programa ganhar outros argumentos, ajuste `args` em `.vscode/launch.json`. Para trocar de thread durante a depuração, use o painel "Call Stack".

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

A divisão de `src/` é uma sugestão. A ideia é `core` não depender de `sim` nem de `ui`, e `ui` só cuidar do desenho: o mutex do `Frame` protege a tela, e os locks das células ficam em `sim`.

## Como ligar a simulação à janela

`src/main.cpp` mostra o uso completo:

1. `loadMap("maps/demo.rmap")` devolve um `Map` com a grade, as entradas, as saídas e as bifurcações.
2. `Window window(map)` abre a janela.
3. A cada volta do laço, chame `window.draw(frame)`. O `Frame` guarda o tempo, os contadores e os veículos.

Para mudar o que aparece na tela, use as funções do `Frame` (`src/ui/frame.hpp`, que não depende da raylib):

| Função | Quando chamar |
|---|---|
| `frame.add(id, row, col)` | o veículo surgiu numa entrada; soma 1 em "Gerados" |
| `frame.move(id, row, col)` | o veículo foi para essa célula |
| `frame.step(id, '>')` | o veículo andou uma célula nesse sentido (`>`, `<`, `^` ou `v`) |
| `frame.finish(id)` | o veículo chegou na saída; some da tela e soma 1 em "Concluídos" |
| `frame.setTime(segundos)` | a cada volta do laço, para atualizar o tempo na tela |
| `frame.find(id)` | devolve uma cópia do veículo, com a linha e a coluna atuais |

Chamar `move`, `step`, `finish` ou `find` com um id que não está na tela lança uma exceção. Essas funções só mudam o desenho: não conferem se a célula está livre nem se é pista.

O `Frame` tem um mutex interno, então qualquer thread pode chamar essas funções direto, sem lock por fora. O `window.draw(frame)` tira uma cópia e desenha a partir dela.

Esse mutex protege só a tela. A ocupação das células precisa de locks próprios na simulação. Se for um por célula, chame `move`, `step` ou `finish` antes de liberar a célula antiga. Na ordem contrária, outro veículo pode entrar nela primeiro e a tela mostra dois veículos no mesmo lugar. A raylib só funciona na thread principal.

## Formato dos arquivos

O leitor do mapa está em `src/core/map.cpp`; o do cenário ainda precisa ser escrito.

Mapa (`maps/demo.rmap`): o desenho fica entre uma linha `grade` e uma linha `fim`, e fora dele linhas começadas por `#` são comentários. No desenho, `.` é fora da via e `> < ^ v` são pista com o sentido permitido. Depois do `fim` vêm `entrada NOME linha coluna`, `saida NOME linha coluna` e `extra linha coluna SENTIDO`, que libera um segundo sentido numa célula de bifurcação (seguir no anel ou sair). Linhas e colunas começam em 0.

Cenário (`config/*.ini`): `nome`, `mapa`, `duracao_s`, `max_veiculos`, `intervalo_min_ms`, `intervalo_max_ms`, `velocidade_min`, `velocidade_max` (células por segundo) e `semente`.
