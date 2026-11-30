"""Ciclo gulosa, Recozido Simulado, Busca Tabu.

A gulosa roda uma vez. Cada etapa entrega a sua melhor solução para a próxima.
Depois da Tabu, a temperatura sobe de novo e o ciclo recomeça a partir dela.
A melhor global é uma cópia à parte e só muda quando aparece um custo menor.
"""


def solve(instance, config, rng):
    """Devolve a melhor solução global."""
    raise NotImplementedError
