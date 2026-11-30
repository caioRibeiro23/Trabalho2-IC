"""Etapa de Busca Tabu.

A cada iteração avalia os vizinhos dos quatro movimentos e aplica o mais barato
que não está proibido, mesmo que piore a rota atual. O movimento inverso fica
proibido por um número fixo de iterações. A aspiração só vale se o vizinho
for melhor que a melhor solução global.
"""


def tabu_stage(instance, solution, tenure, max_iterations, stagnant_limit, global_best):
    """Devolve a melhor solução encontrada nesta etapa."""
    raise NotImplementedError
