#ifndef SEARCH_HPP
#define SEARCH_HPP

#include "instance.hpp"
#include "solution.hpp"

#include <random>
#include <chrono>

using SearchDeadline = std::chrono::steady_clock::time_point;

struct SearchConfig {
    // Parâmetros do Simulated Annealing
    double temperature;
    double alpha;
    double minimum_temperature;
    int sa_max_iterations;

    // Parâmetros da Busca Tabu
    int tabu_tenure;
    int tabu_max_iterations;
    int stagnant_limit;

    // Parâmetros da busca híbrida
    int max_cycles;
    double max_execution_time;
};

Solution sa_stage(
    const Instance& instance,
    const Solution& initial,
    double temperature,
    double alpha,
    double t_min,
    int max_iterations,
    std::mt19937_64& rng,
    SearchDeadline deadline
);

Solution tabu_stage(
    const Instance& instance,
    const Solution& initial,
    int tenure,
    int max_iterations,
    int stagnant_limit,
    const Solution& global_best,
    SearchDeadline deadline
);

Solution solve(
    const Instance& instance,
    const SearchConfig& config,
    std::mt19937_64& rng
);

#endif