# A rotatória escolhida

É a rotatória da Avenida Central, na Cidade Estrutural (SCIA), no Distrito Federal. Ela não tem semáforo, tem uma faixa no anel e cinco ramais de acesso.

- Coordenadas aproximadas do centro: -15.782800, -47.999291
- [Ver no OpenStreetMap](https://www.openstreetmap.org/?mlat=-15.782800&mlon=-47.999291#map=18/-15.782800/-47.999291)

![Mapa da rotatória da Avenida Central](rotatoria-df-osm.png)

## No simulador

O [mapa do simulador](../maps/rotatoria-df.rmap) tem 33×33 células, com o norte para cima, e os veículos circulam no sentido anti-horário. As curvas viraram retas, mas a ordem dos acessos ao redor do anel é a mesma. Cada ramal tem uma entrada e uma saída.

| Acesso | Via no mapa | Entrada (linha, coluna) | Saída (linha, coluna) |
| --- | --- | --- | --- |
| NORDESTE | Ramal a nordeste, sem nome no OpenStreetMap | (0, 19) | (0, 22) |
| NOROESTE | SCIA Quadra 3 – Setor Oeste Conjuntos 1 | (0, 11) | (0, 14) |
| OESTE | Quadra 3 Conjunto 1 Setor Oeste | (18, 0) | (15, 0) |
| SUDOESTE | SCIA Quadra 1 – Setor Oeste Conjunto 1 | (32, 14) | (32, 11) |
| SUDESTE | Avenida Central | (16, 32) | (20, 32) |

A via da Quadra 1 é de mão dupla. No simulador, cada sentido dela ficou numa coluna separada.

Para ver o caminho de cada entrada até cada saída:

```bash
make run ARGS="--rotas"
```
