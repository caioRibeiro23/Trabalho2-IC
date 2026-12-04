#include "instance.hpp"
#include "search.hpp"
#include "validation.hpp"

#include <chrono>
#include <exception>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: f_cvrp_main <caminho-da-instancia>\n";
        return 1;
    }

    try {
        const std::string filepath = argv[1];

        // 2. Lê a instância.
        std::cout << "====================================\n";
        std::cout << "       F-CVRP - SA + BUSCA TABU\n";
        std::cout << "====================================\n";

        std::cout << "\nLendo instancia: " << filepath << '\n';

        Instance instance = read_instance(filepath);

        std::cout << "[OK] Instancia carregada.\n";
        std::cout << "Clientes: " << instance.num_clients << '\n';
        std::cout << "Familias: " << instance.num_families << '\n';
        std::cout << "Veiculos: " << instance.num_vehicles << '\n';
        std::cout << "Capacidade: " << instance.capacity << '\n';

        // 3. Configura os parâmetros dos algoritmos.
        SearchConfig config;

        // Simulated Annealing
        config.temperature = 100.0;
        config.alpha = 0.95;
        config.minimum_temperature = 0.1;
        config.sa_max_iterations = 200;

        // Busca Tabu
        config.tabu_tenure = 5;
        config.tabu_max_iterations = 200;
        config.stagnant_limit = 40;

        // Busca híbrida
        config.max_cycles = 3;
        config.max_execution_time = 60.0;

        // 4. Inicializa o gerador de números aleatórios.
        std::mt19937_64 rng(
            static_cast<unsigned long long>(
                std::chrono::steady_clock::now()
                    .time_since_epoch()
                    .count()
            )
        );

        // 5. Executa a busca híbrida.
        std::cout << "\nIniciando busca hibrida...\n";

        auto start = std::chrono::steady_clock::now();

        Solution result = solve(instance, config, rng);

        // Verifica se a solução retornada é válida.
        validate_solution(instance, result);

        std::cout << "\n[OK] Solucao validada com sucesso.\n";

        auto end = std::chrono::steady_clock::now();

        double elapsed_seconds =
            std::chrono::duration<double>(end - start).count();

        // 6. Exibe os resultados.
        std::cout << "\n====================================\n";
        std::cout << "             RESULTADO\n";
        std::cout << "====================================\n";

        std::cout << std::fixed << std::setprecision(2);

        std::cout << "Custo total: " << result.cost << '\n';
        std::cout << "Tempo de execucao: "
                  << elapsed_seconds << " segundos\n";

        std::cout << "\nRotas encontradas:\n";

        for (std::size_t i = 0; i < result.routes.size(); ++i) {
            std::cout << "Veiculo " << i + 1 << ": 0";

            for (int client : result.routes[i]) {
                std::cout << " -> " << client;
            }

            std::cout << " -> 0\n";
            std::cout << "Carga: " << result.loads[i]
                      << "/" << instance.capacity << '\n';
        }

        std::cout << "\nClientes nao visitados: ";

        if (result.unvisited.empty()) {
            std::cout << "nenhum";
        } else {
            for (int client : result.unvisited) {
                std::cout << client << " ";
            }
        }

        std::cout << "\n\nExecucao finalizada.\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "\nERRO: " << error.what() << '\n';
        return 1;
    }
}
