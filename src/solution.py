"""Uma solução: K rotas, clientes não visitados, carga de cada rota e custo total.

O custo é só a soma das arestas. Não há penalidade.
"""


class Solution:
    def __init__(self, routes, unvisited, loads, cost):
        self.routes = routes
        self.unvisited = unvisited
        self.loads = loads
        self.cost = cost

    def copy(self):
        raise NotImplementedError


def route_cost(instance, route):
    """Custo de uma rota, incluindo a saída e a volta ao depósito."""
    raise NotImplementedError


def total_cost(instance, routes):
    raise NotImplementedError
