# Roadmap

Entrega até **12/12/2026 às 23:55** pelo Ambiente Virtual. Não há entrega com atraso.

A ordem abaixo segue a dica do enunciado (seção 6.8): primeiro um veículo sem threads, depois as threads, depois o resto. Cada etapa termina com algo que dá para rodar e conferir.

## 1. Mapa e leitura de arquivos (sem threads)

- [x] Desenhar a [rotatória escolhida](docs/rotatoria-df.md) numa grade de no mínimo 25×25 em `maps/`, de faixa única.
- [x] Ler o arquivo `.rmap`: células de pista, sentido permitido, entradas e saídas.
- [x] Validar o mapa: linhas do mesmo tamanho, entradas e saídas sobre pista.
- [x] Validar que os caminhos entre entradas e saídas são contínuos.
- [ ] Ler o cenário `.ini` e recusar valores inválidos com mensagem clara.
- [x] Calcular o percurso de uma entrada até uma saída respeitando os sentidos.

`make run ARGS="--rotas"` carrega o mapa e imprime o percurso de cada entrada para cada saída.

## 2. Um veículo, uma thread só

- [ ] Estrutura do veículo: identificador, velocidade, posição atual, entrada e saída.
- [ ] Mover o veículo célula a célula pela rota, só entre células adjacentes e permitidas.
- [ ] Mostrar a grade em texto simples a cada passo.

Pronto quando: um veículo entra, percorre a rota e sai, visível na tela.

## 3. Threads e ocupação das células

- [ ] Uma thread por veículo.
- [ ] Primeira versão: um único lock na rotatória inteira, um veículo por vez.
- [ ] Segunda versão: controle por célula, para veículos em trechos livres andarem ao mesmo tempo.
- [ ] Garantir que dois veículos nunca ocupam a mesma célula.
- [ ] Tratar o anel cheio: se cada veículo espera o da frente num ciclo, todos travam (deadlock). Decidir como evitar.
- [ ] Decidir a regra de preferência na entrada do anel.
- [ ] Encerrar todas as threads de forma limpa ao fim da simulação.

Pronto quando: vários veículos circulam ao mesmo tempo, sem colisão, sem travar, e `make tsan` não acusa data race.

## 4. Gerador de veículos

- [ ] Thread do gerador criando veículos nas entradas, em intervalos regulares ou aleatórios.
- [ ] Escolher para cada veículo uma saída que tenha caminho a partir da entrada.
- [ ] Fila de entrada quando a célula de entrada está ocupada.
- [ ] Respeitar o limite de veículos e a duração do cenário.

Pronto quando: o cenário roda do início ao fim só com o arquivo de configuração.

## 5. Estatísticas

- [ ] Veículos gerados, na grade e concluídos.
- [ ] Tempo de viagem e tempo de espera, médio e máximo.
- [ ] Tamanho das filas de entrada.
- [ ] Proteger os contadores, já que todas as threads escrevem neles.
- [ ] Imprimir o resumo ao final.

## 6. Interface

O mínimo é texto ou ncurses; raylib é opcional e não substitui nenhum requisito.

- [x] Grade com as pistas e os sentidos de circulação.
- [x] Células de entrada (verde) e de saída (vermelho).
- [ ] Posição e identificador de cada veículo.
- [ ] Tempo de execução e estatísticas.
- [ ] Leitura sincronizada do estado: a tela nunca pode mostrar dois veículos na mesma célula.
- [ ] Opcional: interface ncurses.
- [x] Opcional: interface gráfica com raylib.

## 7. Cenários

A configuração dinâmica (parâmetros lidos de arquivo) é o que permite a nota total da implementação; cenários fixos no código valem no máximo 80%.

- [ ] Ajustar `config/light.ini`, `config/moderate.ini` e `config/heavy.ini` ao mapa real.
- [ ] Rodar os três e guardar as estatísticas.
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
