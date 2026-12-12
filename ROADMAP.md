# Roadmap

Entrega até **12/12/2026 às 23:55** pelo Ambiente Virtual. Não há entrega com atraso.

A ordem abaixo segue a dica do enunciado (seção 6.8): primeiro um veículo sem threads, depois as threads, depois o resto. Cada etapa termina com algo que dá para rodar e conferir.

## 1. Mapa e leitura de arquivos (sem threads)

- [x] Desenhar a [rotatória escolhida](docs/rotatoria-df.md) numa grade de no mínimo 25×25 em `maps/`, de faixa única.
- [x] Ler o arquivo `.rmap`: células de pista, sentido permitido, entradas e saídas.
- [x] Validar o mapa: linhas do mesmo tamanho, entradas e saídas sobre pista.
- [x] Validar que os caminhos entre entradas e saídas são contínuos.
- [x] Ler o cenário `.ini` e recusar valores inválidos com mensagem clara.
- [x] Calcular o percurso de uma entrada até uma saída respeitando os sentidos.

`make run ARGS="--rotas"` carrega o mapa e imprime o percurso de cada entrada para cada saída.

## 2. Um veículo, uma thread só

- [x] Estrutura do veículo: identificador, velocidade, posição atual, entrada e saída.
- [x] Mover o veículo célula a célula pela rota, só entre células adjacentes e permitidas.
- [x] Mostrar a grade em texto simples a cada passo.

Pronto quando: um veículo entra, percorre a rota e sai, visível na tela.

## 3. Threads e ocupação das células

- [x] Uma thread por veículo.
- [ ] Primeira versão: um único lock na rotatória inteira, um veículo por vez.
- [x] Segunda versão: controle por célula, para veículos em trechos livres andarem ao mesmo tempo.
- [x] Garantir que dois veículos nunca ocupam a mesma célula.
- [x] Tratar o anel cheio: se cada veículo espera o da frente num ciclo, todos travam (deadlock). Decidir como evitar.
- [x] Decidir a regra de preferência na entrada do anel.
- [x] Encerrar todas as threads de forma limpa ao fim da simulação.

Pronto quando: vários veículos circulam ao mesmo tempo, sem colisão, sem travar, e `make tsan` não acusa data race.

## 4. Gerador de veículos

- [x] Thread do gerador criando veículos nas entradas, em intervalos regulares ou aleatórios.
- [x] Escolher para cada veículo uma saída que tenha caminho a partir da entrada.
- [x] Fila de entrada quando a célula de entrada está ocupada.
- [x] Respeitar o limite de veículos e a duração do cenário.

Pronto quando: o cenário roda do início ao fim só com o arquivo de configuração.

## 5. Estatísticas

- [x] Veículos gerados, na grade e concluídos.
- [x] Tempo de viagem e tempo de espera, médio e máximo.
- [x] Tamanho das filas de entrada.
- [x] Proteger os contadores, já que todas as threads escrevem neles.
- [x] Imprimir o resumo ao final.

## 6. Interface

O mínimo é texto ou ncurses; raylib é opcional e não substitui nenhum requisito.

- [x] Grade com as pistas e os sentidos de circulação.
- [x] Células de entrada (verde) e de saída (vermelho).
- [x] Posição e identificador de cada veículo.
- [x] Tempo de execução e estatísticas.
- [x] Leitura sincronizada do estado: a tela nunca pode mostrar dois veículos na mesma célula.
- [ ] Opcional: interface ncurses.
- [x] Opcional: interface gráfica com raylib.

## 7. Cenários

A configuração dinâmica (parâmetros lidos de arquivo) é o que permite a nota total da implementação; cenários fixos no código valem no máximo 80%.

- [x] Ajustar `config/light.ini`, `config/moderate.ini` e `config/heavy.ini` ao mapa real.
- [x] Rodar os três e guardar as estatísticas. Ver [docs/resultados](docs/resultados/README.md).
- [ ] Interpretar os resultados: onde forma fila, o que sugere intervenção na via.

## 8. Opcional: múltiplas faixas

- [ ] Identificar cada faixa no mapa e os pontos onde a troca é permitida.
- [ ] Trocar só para faixa adjacente e só com a célula de destino livre.

## 9. Relatório (20 pontos)

Máximo de quatro páginas, no modelo de artigos da SBC, em `docs/`.

- [ ] Rotatória escolhida, com link, coordenadas e imagem da fonte.
- [ ] Recursos compartilhados e seções críticas.
- [ ] Mecanismos de sincronização usados.
- [ ] Estratégia de geração de veículos e definição dos cenários.
- [ ] Cenários executados, estatísticas e interpretação.
- [ ] Instruções de compilação e execução em Linux.

## 10. Entrega

- [ ] Testar do zero em Ubuntu 24.04: clonar, `./scripts/setup.sh`, `make`, rodar cada cenário.
- [ ] Atualizar o README com os comandos reais de execução.
- [ ] Fazer commit de tudo e gerar o zip: `make package MATRICULAS="..."`. Sem `.git`, objetos ou executáveis.
- [ ] Conferir o nome: matrículas separadas por hífen, seguidas do MD5 do próprio arquivo.
- [ ] Uma única pessoa gera o zip final, para o hash não mudar.
- [ ] Submeter no Ambiente Virtual.
