# Resultados dos cenários

Gerados em 12/12/2026 pelo código do PR `feat/tempo-no-anel`, com os três cenários rodando ao mesmo tempo, cada um em um processo:

```bash
for c in light moderate heavy; do
  ./build/release/rotatoria --terminal --csv docs/resultados/$c.csv config/$c.ini > docs/resultados/$c.txt &
done; wait
```

- `<cenário>.txt`: uma linha de estado por segundo e o resumo final.
- `<cenário>.csv`: uma linha por veículo. Tempos em segundos desde o início da simulação; `viagem_s` vai da criação à saída; `espera_total_s` é a viagem menos a viagem mínima (passos × 1/velocidade); `tempo_anel_s` vai da célula de junção até soltar a última célula do anel.

A semente fixa repete a mesma sequência de veículos (entrada, saída, velocidade e intervalo). A ordem em que as threads conseguem as células depende do escalonador do sistema operacional, então os tempos variam um pouco entre execuções: no heavy, a duração total ficou entre 223 e 237 s em cinco execuções.
