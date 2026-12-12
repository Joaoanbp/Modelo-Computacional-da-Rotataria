# Simulador de rotatória

Trabalho final de Programação Concorrente (IDP, 2026/2), feito em C17 com POSIX Threads. O programa simula a rotatória da Avenida Central, na Cidade Estrutural (DF), onde cada veículo é uma thread e disputa as células da pista com os outros.

- [Relatório](docs/relatorio/relatorio.pdf)
- [A rotatória escolhida](docs/rotatoria-df.md)
- [Resultados dos cenários](docs/resultados/README.md)
- [Andamento do trabalho](ROADMAP.md)

## Como rodar

```bash
./scripts/setup.sh   # instala o compilador e as bibliotecas que a raylib usa
make                 # a primeira vez precisa de internet para baixar a raylib 5.5
make run             # abre a janela com o cenário moderado
```

Para escolher o cenário ou rodar sem janela, use `ARGS`:

```bash
make run ARGS="config/light.ini"
make run ARGS="config/moderate.ini"
make run ARGS="config/heavy.ini"
make run ARGS="--terminal config/heavy.ini"
make run ARGS="--terminal --csv heavy.csv config/heavy.ini"
make run ARGS="--rotas"
```

| Opção | O que faz |
|---|---|
| `--terminal` | desenha a grade no terminal, sem abrir a janela |
| `--csv ARQUIVO` | grava uma linha por veículo no final |
| `--rotas` | só mostra o caminho de cada entrada até cada saída |

Se não houver tela, como numa conexão SSH, o programa passa para o terminal automaticamente. Quando a saída vai para um arquivo, ele escreve só os números, uma vez por segundo.

Ao fechar a janela, o gerador para de criar veículos e os que já foram criados terminam o percurso, inclusive os da fila. O andamento continua no terminal e o resumo aparece no final.

## Outros comandos

| Comando | O que faz |
|---|---|
| `make debug` | compila para depurar, em `build/debug/rotatoria` |
| `make tsan` | compila com o ThreadSanitizer, que procura data races |
| `make clean` | apaga a pasta `build/` |
| `make package MATRICULAS="111 222 333"` | gera o `.zip` da entrega a partir do último commit, com o relatório e o código |

Para procurar data races:

```bash
make tsan && setarch -R ./build/tsan/rotatoria --terminal config/light.ini
```

O `setarch -R` é necessário porque o ThreadSanitizer do GCC 13 não abre em kernels mais novos sem ele. Também aparece o aviso `too long mutex cycle found`: o ThreadSanitizer vê que as células do anel formam um círculo, mas não sabe que o semáforo impede o deadlock.

No VS Code, a configuração "Depurar rotatoria" compila, pergunta o cenário e abre o programa no depurador.

## Como funciona

```
config/      cenários
maps/        mapas
src/core/    mapa, rotas, cenário e relógio
src/sim/     pista, veículos, gerador e estatísticas
src/ui/      janela e terminal
docs/        relatório e resultados
scripts/     instalação e entrega
```

Cada célula tem um mutex, e o veículo que está nela é quem está com o mutex. Para andar, ele trava a próxima célula, muda a posição na tela e só depois solta a célula antiga. Assim dois veículos nunca ficam no mesmo lugar.

O anel poderia travar se ficasse cheio, com cada veículo esperando o da frente. Para isso não acontecer, um semáforo tem uma vaga a menos que o número de células do anel, então sempre sobra uma livre. Quem está circulando tem preferência: antes de entrar, o veículo espera a célula anterior à junção ficar vazia.

O gerador é outra thread. Ele sorteia a entrada, a saída, a velocidade e o intervalo até o próximo veículo, usando a semente do cenário.

A janela e o terminal não leem direto os dados que as threads alteram. Eles pedem uma cópia do `Frame` (posições) e do `Stats` (filas e tempos), feita com o mutex travado. O total de veículos criados vem do gerador, que tem o próprio mutex, e as vagas do anel vêm do valor do semáforo. As funções da raylib só podem ser usadas na thread principal.

| Arquivo | O que tem |
|---|---|
| `src/sim/road.c` | mutex das células e semáforo do anel |
| `src/sim/vehicle.c` | thread do veículo |
| `src/sim/generator.c` | thread do gerador |
| `src/sim/stats.c` | filas, tempos e números da tela |
| `src/sim/report.c` | resumo final e CSV |
| `src/ui/frame.c` | posição dos veículos na tela |

## Cenários

Cada linha de `config/*.ini` é uma `chave = valor`, sem espaços no valor. Linhas que começam com `#` são comentários, e todas as chaves são obrigatórias.

| Chave | Significado |
|---|---|
| `nome` | nome que aparece no terminal e no resumo |
| `mapa` | caminho do arquivo `.rmap` |
| `duracao_s` | por quantos segundos o gerador cria veículos |
| `max_veiculos` | máximo de veículos criados |
| `intervalo_min_ms`, `intervalo_max_ms` | tempo entre um veículo e o próximo |
| `velocidade_min`, `velocidade_max` | velocidade em células por segundo |
| `semente` | repetir a semente repete os veículos sorteados |

## Mapas

O desenho fica entre `grade` e `fim`. O `.` é fora da pista e `>`, `<`, `^` e `v` são a pista e o sentido dela. Depois de `fim` vêm os acessos, com linha e coluna começando em 0:

```
entrada NOME linha coluna
saida   NOME linha coluna
extra   linha coluna SENTIDO
```

O `extra` marca uma bifurcação, onde o veículo pode seguir no anel ou sair. O mapa precisa ter entre 25×25 e 100×100 células e um caminho de cada entrada até cada saída. O programa confere isso ao abrir e mostra o motivo se algo estiver errado.
