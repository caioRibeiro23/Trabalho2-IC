#pragma once

#include "instance.hpp"

#include <vector>

/**
 * Uma solução: K rotas, clientes não visitados, carga de cada rota e custo total.
 * O custo é só a soma das arestas. Não há penalidade.
 */
struct Solution {
    std::vector<std::vector<int>> routes;
    std::vector<int> unvisited;
    std::vector<int> loads;
    double cost;

    Solution copy() const;
};

/** Custo de uma rota, incluindo a saída e a volta ao depósito. */
double route_cost(const Instance& instance, const std::vector<int>& route);

double total_cost(const Instance& instance,
                  const std::vector<std::vector<int>>& routes);
