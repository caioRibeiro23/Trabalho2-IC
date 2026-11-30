"""Etapa de Recozido Simulado.

A cada iteração sorteia um movimento. Aceita se o custo não piora.
Se piora e a solução continua viável, aceita com probabilidade e^(-delta / T).
A temperatura cai com T = alfa * T até o mínimo ou o limite de iterações.
"""


def sa_stage(instance, solution, temperature, alpha, t_min, max_iterations, rng):
    """Devolve a melhor solução encontrada nesta etapa."""
    raise NotImplementedError
