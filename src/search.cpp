#include "search.hpp"
#include "constructive.hpp"

#include <chrono>
#include <stdexcept>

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

    // Marca o início da execução.
    const auto start_time = std::chrono::steady_clock::now();

    const auto deadline = start_time +
    std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(config.max_execution_time)
    );

    // Algoritmo construtivo
    Solution current = build_initial(instance);

    Solution global_best = current;

    // Executa os ciclos de SA seguido de Busca Tabu.
    for (int cycle = 1; cycle <= config.max_cycles; cycle++) {

        // Verifica o tempo antes de iniciar um novo ciclo.
        auto current_time = std::chrono::steady_clock::now();

        double elapsed_time =
            std::chrono::duration<double>(
                current_time - start_time
            ).count();

        if (elapsed_time >= config.max_execution_time) {
            break;
        }

        // ETAPA 1: SIMULATED ANNEALING
        //
        // A temperatura volta ao valor inicial em cada ciclo.
        // O SA começa a partir da solução devolvida pela Busca Tabu no ciclo anterior.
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

        // Atualiza a melhor solução global caso o SA encontre uma solução melhor.
        if (sa_result.cost < global_best.cost) {
            global_best = sa_result;
        }

        if (std::chrono::steady_clock::now() >= deadline) {
            break;
        }

        // ETAPA 2: BUSCA TABU
        // A Busca Tabu começa a partir do resultado do SA.
        // A melhor solução global é utilizada no critério de aspiração.
        Solution tabu_result = tabu_stage(
            instance,
            sa_result,
            config.tabu_tenure,
            config.tabu_max_iterations,
            config.stagnant_limit,
            global_best,
            deadline
        );

        // Atualiza a melhor solução global caso a Busca Tabu encontre uma solução melhor.
        if (tabu_result.cost < global_best.cost) {
            global_best = tabu_result;
        }

        // O próximo ciclo começa a partir da melhor solução encontrada pela etapa de Busca Tabu.
        current = tabu_result;
    }

    return global_best;
}
