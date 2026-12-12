# Andamento do trabalho

A entrega é até 12/12/2026 às 23:55, pelo Ambiente Virtual, e não aceita atraso.

## Pronto

### Mapa e cenários

- [x] Rotatória real numa grade de 33×33, com cinco entradas e cinco saídas
- [x] Leitura do mapa e dos cenários, com mensagem quando algo está errado
- [x] Caminho mais curto de cada entrada até cada saída
- [x] Três cenários em arquivo: leve, moderado e pesado

### Simulação

- [x] Uma thread por veículo e uma thread para o gerador
- [x] Um mutex por célula, sem dois veículos no mesmo lugar
- [x] Semáforo no anel para não dar deadlock
- [x] Preferência para quem já está circulando
- [x] Fila quando a entrada está ocupada
- [x] Todas as threads terminam antes de o programa fechar
- [x] Teste com o ThreadSanitizer, que não achou data race

### Interface e estatísticas

- [x] Janela com a raylib e modo terminal
- [x] Grade com os sentidos, as entradas, as saídas e o id de cada veículo
- [x] Tempo, filas, viagem e espera atualizados durante a simulação
- [x] Resumo no final e arquivo CSV
- [x] Resultados dos três cenários em [docs/resultados](docs/resultados/README.md)

### Entrega

- [x] Relatório no modelo da SBC, com quatro páginas, em [docs/relatorio](docs/relatorio/relatorio.pdf)
- [x] `make package` gera o zip com o relatório e o código, sem o `.git` e sem o enunciado
- [x] Zip testado do zero no Ubuntu 24.04, com os três cenários no terminal

## Falta

- [ ] Revisar o trecho marcado com `REVISAR` no `relatorio.tex` e gerar o PDF de novo, se mudar algo
- [ ] Todo o grupo ler o relatório e conferir se sabe explicar cada parte
- [ ] Conferir se o laboratório tem internet, porque o primeiro `make` baixa a raylib
- [ ] Uma pessoa só gerar o zip final, com tudo já na `main`: `make package MATRICULAS="111 222 333"`
- [ ] Enviar pelo Ambiente Virtual

## Não fizemos

- Duas faixas no anel, que são opcionais no enunciado
