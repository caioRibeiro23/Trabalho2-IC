"""Leitura de uma instância do F-CVRP (Bernardino e Paias).

Formato do arquivo, uma informação por linha:
1. |N|  L  V  Q  K
2. tamanho de cada família
3. visitas exigidas de cada família
4. demanda de cada família
5. em diante, a matriz de custos
"""


class Instance:
    def __init__(self, n_nodes, n_families, total_visits, capacity, n_vehicles,
                 family_sizes, required_visits, demands, cost):
        self.n_nodes = n_nodes
        self.n_families = n_families
        self.total_visits = total_visits
        self.capacity = capacity
        self.n_vehicles = n_vehicles
        self.family_sizes = family_sizes
        self.required_visits = required_visits
        self.demands = demands
        self.cost = cost


def load_instance(path):
    """Lê o arquivo e devolve uma Instance."""
    raise NotImplementedError
