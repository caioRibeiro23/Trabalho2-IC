#include "search.hpp"
#include "constructive.hpp"

#include <chrono>
#include <stdexcept>

namespace {

bool fits_capacity(const Instance& instance, const Solution& solution) {
    for (int load : solution.loads) {
        if (load > instance.capacity) {
            return false;
        }
    }
    return true;
}

}  // namespace

Solution solve(
    const Instance& instance,
    const SearchConfig& config,
    std::mt19937_64& rng
) {
    if (config.max_cycles <= 0) {
        throw std::invalid_argument(
            "O numero maximo de ciclos deve ser positivo."
        );
    }

    if (config.max_execution_time <= 0.0) {
        throw std::invalid_argument(
            "O tempo maximo de execucao deve ser positivo."
        );
    }

    const auto start_time = std::chrono::steady_clock::now();

    const auto deadline = start_time +
    std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(config.max_execution_time)
    );

    // A gulosa continua sendo o começo. Se ela já cabe em Q, é o primeiro melhor.
    Solution current = build_initial(instance, rng);

    bool has_best = fits_capacity(instance, current);
    Solution global_best = current;

    for (int cycle = 1; cycle <= config.max_cycles; cycle++) {
        const auto current_time = std::chrono::steady_clock::now();
        const double elapsed_time =
            std::chrono::duration<double>(current_time - start_time).count();

        if (elapsed_time >= config.max_execution_time) {
            break;
        }

        Solution sa_result = sa_stage(
            instance,
            current,
            config.temperature,
            config.alpha,
            config.minimum_temperature,
            config.sa_max_iterations,
            rng,
            deadline
        );

        // A solução estourada não entra na comparação de custo.
        if (!has_best || sa_result.cost < global_best.cost) {
            global_best = sa_result;
            has_best = true;
        }

        if (std::chrono::steady_clock::now() >= deadline) {
            break;
        }

        Solution tabu_result = tabu_stage(
            instance,
            sa_result,
            config.tabu_tenure,
            config.tabu_max_iterations,
            config.stagnant_limit,
            global_best,
            deadline
        );

        if (tabu_result.cost < global_best.cost) {
            global_best = tabu_result;
        }

        current = tabu_result;
    }

    if (!has_best) {
        throw std::runtime_error(
            "Nenhuma solucao viavel foi encontrada."
        );
    }

    return global_best;
}