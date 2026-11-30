# Trabalho 2 — F-CVRP

DCC136, Inteligência Computacional, UFJF, 2026.3.
Caio Ribeiro e Vinicius Campos.

Método: solução gulosa, depois um ciclo de Recozido Simulado e Busca Tabu.
As instâncias são as de Bernardino e Paias:
https://familytsp.rd.ciencias.ulisboa.pt/cftsp-instances/

## Pastas

- `src/instance.py` lê o arquivo.
- `src/solution.py` guarda as rotas e o custo.
- `src/constructive.py` monta a solução inicial.
- `src/operators.py` faz Relocate, Swap, 2-opt e In-Out.
- `src/sa.py` e `src/tabu.py` são as duas etapas.
- `src/hybrid.py` junta o ciclo e guarda a melhor solução global.
- `src/main.py` roda uma instância.
- `experiments/run.py` roda a amostra, com 10 sementes por arquivo.
- `tests/test_example.py` é o exemplo das três famílias.

A ordem de implementar é essa mesma: leitura, solução, gulosa, movimentos no exemplo, e só então as duas buscas.

## Como rodar

```
py -3 -m src.main caminho\da\instancia.txt
py -3 experiments\run.py
```
