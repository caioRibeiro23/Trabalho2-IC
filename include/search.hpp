#pragma once

#include "instance.hpp"
#include "solution.hpp"

#include <random>

struct SearchConfig {
    double temperature;
    double alpha;
    double minimum_temperature;
    int sa_max_iterations;
    int tabu_tenure;
    int tabu_max_iterations;
    int stagnant_limit;
};

/** Devolve a melhor solução encontrada nesta etapa de Recozido Simulado. */
Solution sa_stage(const Instance&, const Solution&, double temperature,
                  double alpha, double t_min, int max_iterations,
                  std::mt19937_64& rng);

/** Devolve a melhor solução encontrada nesta etapa de Busca Tabu. */
Solution tabu_stage(const Instance&, const Solution&, int tenure,
                    int max_iterations, int stagnant_limit,
                    const Solution& global_best);

/** Devolve a melhor solução global do ciclo híbrido. */
Solution solve(const Instance&, const SearchConfig&, std::mt19937_64& rng);
