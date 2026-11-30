"""Os quatro movimentos. Cada um devolve o vizinho, ou None se o movimento é inválido.

Relocate move um cliente. Swap troca dois. 2-opt inverte um trecho da mesma rota.
In-Out troca um visitado por outro da mesma família que estava de fora.
Nenhum movimento pode esvaziar uma rota nem criar uma rota nova.
"""


def relocate(instance, solution, customer, route_from, route_to, position):
    raise NotImplementedError


def swap(instance, solution, customer_a, customer_b):
    raise NotImplementedError


def two_opt(instance, solution, route, i, j):
    raise NotImplementedError


def in_out(instance, solution, leaving, entering, route, position):
    raise NotImplementedError
