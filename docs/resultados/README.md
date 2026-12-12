# Resultados dos cenários

Rodamos os três cenários ao mesmo tempo em 12/12/2026, cada um em um processo. Para repetir, compile com `make` e rode na raiz do projeto:

```bash
for c in light moderate heavy; do
  ./build/release/rotatoria --terminal --csv docs/resultados/$c.csv config/$c.ini > docs/resultados/$c.txt &
done; wait
```

| Cenário | Veículos | Duração | Vazão (veículos/min) | Viagem média | Espera média | Tempo médio no anel | Maior fila |
|---|---|---|---|---|---|---|---|
| `light` | 20 | 47,9 s | 25,1 | 13,60 s | 0,68 s | 8,79 s | 0 |
| `moderate` | 74 | 73,3 s | 60,6 | 19,11 s | 4,43 s | 13,05 s | 1 |
| `heavy` | 300 | 222,9 s | 80,7 | 89,88 s | 65,17 s | 26,56 s | 44 |

A duração vai até o último veículo sair. A maior fila é a de um único acesso, e no `heavy` foi a do OESTE.

No `heavy`, os veículos chegam mais rápido do que a rotatória consegue escoar. Da espera média de 65,17 s, 36,32 s foram na fila do acesso, 1,37 s para entrar no anel e o resto atrás de células ocupadas no caminho.

## Arquivos

Cada cenário tem um `.txt`, com a situação a cada segundo e o resumo no final, e um `.csv`, com uma linha por veículo.

No CSV, os tempos estão em segundos. As colunas que marcam um momento contam a partir do início da simulação.

| Coluna | Significado |
|---|---|
| `id` | número do veículo, na ordem de criação |
| `entrada`, `saida` | acessos sorteados |
| `velocidade` | células por segundo |
| `criado_s` | momento em que o veículo foi criado |
| `entrou_s` | momento em que ocupou a célula de entrada |
| `saiu_s` | momento em que saiu do mapa |
| `viagem_s` | tempo da criação até a saída |
| `espera_fila_s` | tempo esperando a célula de entrada |
| `espera_anel_s` | tempo esperando uma vaga no anel e a preferência de quem circula |
| `espera_total_s` | viagem menos o tempo que ela levaria com a pista vazia |
| `entrou_anel_s` | momento em que entrou no anel |
| `saiu_anel_s` | momento em que saiu do anel |
| `tempo_anel_s` | tempo dentro do anel |

## Se rodar de novo

A semente repete a entrada, a saída, a velocidade e o intervalo de cada veículo. Os tempos mudam um pouco, porque é o sistema operacional que decide a ordem em que as threads rodam. Em cinco execuções, o `heavy` durou entre 223 e 237 s.
