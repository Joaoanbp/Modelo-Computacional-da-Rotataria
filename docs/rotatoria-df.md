# Rotatória da Avenida Central — Cidade Estrutural, DF

A rotatória fica na Cidade Estrutural (SCIA), com centro aproximado em **−15.782800, −47.999291**. A cartografia do OpenStreetMap registra uma faixa no anel, cinco ramais de acesso e nenhuma sinalização semafórica no cruzamento. [Mapa público](https://www.openstreetmap.org/?mlat=-15.782800&mlon=-47.999291#map=18/-15.782800/-47.999291) · [Via 243210715](https://www.openstreetmap.org/way/243210715)

![Mapa público da rotatória da Avenida Central e dos cinco ramais de acesso](rotatoria-df-osm.png)

O modelo usa uma [grade de 33×33 células](../maps/rotatoria-df.rmap), com o norte para cima e uma faixa de circulação no sentido anti-horário. A grade simplifica as curvas e preserva a ordem em que os acessos se conectam ao anel. Cada ramal tem uma célula de entrada e uma de saída. No ramal da Quadra 1, a via cartográfica de mão dupla foi representada por dois sentidos em células separadas.

| Acesso na grade | Via no mapa público | Entrada (linha, coluna) | Saída (linha, coluna) |
| --- | --- | --- | --- |
| NORDESTE | Ramal a nordeste, sem nome no OpenStreetMap | (0, 19) | (0, 22) |
| NOROESTE | SCIA Quadra 3 – Setor Oeste Conjuntos 1 | (0, 11) | (0, 14) |
| OESTE | Quadra 3 Conjunto 1 Setor Oeste | (18, 0) | (15, 0) |
| SUDOESTE | SCIA Quadra 1 – Setor Oeste Conjunto 1 | (32, 14) | (32, 11) |
| SUDESTE | Avenida Central | (16, 32) | (20, 32) |

O carregamento verifica se cada entrada alcança as cinco saídas. A busca em largura considera os sentidos de cada célula e suas bifurcações, encerrando o percurso ao atingir uma saída. Cada rota retornada tem o menor número de passos na grade.

```bash
make run ARGS="--rotas"
```

Cartografia © colaboradores do OpenStreetMap. [Créditos e licenças](https://www.openstreetmap.org/copyright).
