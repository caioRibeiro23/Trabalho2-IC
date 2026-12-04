#include "search.hpp"
#include "instance.hpp"
#include "solution.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("FALHA: " + message);
    }
}

// Cria a mesma instância artificial utilizada nos testes anteriores.
Instance create_instance() {
    Instance instance;

    instance.num_clients = 8;
    instance.num_families = 2;
    instance.total_required_visits = 4;
    instance.num_vehicles = 2;
    instance.capacity = 8;

    instance.family_sizes = {4, 4};
    instance.required_visits = {2, 2};
    instance.family_demands = {2, 3};

    instance.client_family = {
        -1,
        0, 0, 0, 0,
        1, 1, 1, 1
    };

    instance.costs.resize(9, std::vector<int>(9, 0));

    for (int i = 0; i <= instance.num_clients; i++) {
        for (int j = 0; j <= instance.num_clients; j++) {
            if (i != j) {
                instance.costs[i][j] = std::abs(i - j) * 10 + 1;
            }
        }
    }

    return instance;
}

// Verifica se a solução respeita todas as restrições.
void validate_solution(
    const Instance& instance,
    const Solution& solution
) {
    check(
        static_cast<int>(solution.routes.size()) == instance.num_vehicles,
        "Quantidade incorreta de rotas."
    );

    check(
        static_cast<int>(solution.loads.size()) == instance.num_vehicles,
        "Quantidade incorreta de cargas."
    );

    std::vector<int> visits(instance.num_families, 0);
    std::vector<bool> visited(instance.num_clients + 1, false);

    // Verifica as rotas.
    for (int r = 0; r < instance.num_vehicles; r++) {
        const auto& route = solution.routes[r];

        check(!route.empty(), "Existe uma rota vazia.");

        int calculated_load = 0;

        for (int client : route) {
            check(
                client >= 1 && client <= instance.num_clients,
                "Identificador de cliente invalido."
            );

            check(
                !visited[client],
                "Cliente duplicado nas rotas."
            );

            visited[client] = true;

            int family = instance.client_family[client];

            visits[family]++;

            calculated_load += instance.family_demands[family];
        }

        check(
            calculated_load == solution.loads[r],
            "Carga armazenada diferente da carga calculada."
        );

        check(
            calculated_load <= instance.capacity,
            "Capacidade do veiculo excedida."
        );
    }

    // Verifica as visitas exigidas por família.
    for (int f = 0; f < instance.num_families; f++) {
        check(
            visits[f] == instance.required_visits[f],
            "Quantidade de visitas incorreta para uma familia."
        );
    }

    // Verifica a lista de clientes não visitados.
    std::vector<bool> listed_unvisited(
        instance.num_clients + 1,
        false
    );

    for (int client : solution.unvisited) {
        check(
            client >= 1 && client <= instance.num_clients,
            "Cliente invalido em unvisited."
        );

        check(
            !listed_unvisited[client],
            "Cliente duplicado em unvisited."
        );

        check(
            !visited[client],
            "Cliente aparece nas rotas e em unvisited."
        );

        listed_unvisited[client] = true;
    }

    for (int client = 1; client <= instance.num_clients; client++) {
        check(
            visited[client] || listed_unvisited[client],
            "Cliente ausente das rotas e de unvisited."
        );
    }

    // Verifica o custo armazenado.
    double calculated_cost = total_cost(
        instance,
        solution.routes
    );

    check(
        std::abs(calculated_cost - solution.cost) < 0.000001,
        "Custo armazenado diferente do custo calculado."
    );
}

// Configuração utilizada nos testes.
SearchConfig create_config() {
    SearchConfig config;

    config.temperature = 100.0;
    config.alpha = 0.95;
    config.minimum_temperature = 0.1;
    config.sa_max_iterations = 200;

    config.tabu_tenure = 5;
    config.tabu_max_iterations = 200;
    config.stagnant_limit = 40;

    config.max_cycles = 3;
    config.max_execution_time = 60.0;

    return config;
}

// Teste 1: execução completa da busca híbrida.
void test_search_execution() {
    std::cout << "\n=== TESTE 1: EXECUCAO DA BUSCA HIBRIDA ===\n";

    Instance instance = create_instance();
    SearchConfig config = create_config();

    std::mt19937_64 rng(42);

    Solution result = solve(instance, config, rng);

    validate_solution(instance, result);

    std::cout << "Custo final: " << result.cost << '\n';

    std::cout << "Busca hibrida executada corretamente!\n";
}

// Teste 2: verifica se diferentes quantidades de ciclos funcionam.
void test_search_different_cycles() {
    std::cout << "\n=== TESTE 2: DIFERENTES QUANTIDADES DE CICLOS ===\n";

    Instance instance = create_instance();

    SearchConfig config = create_config();

    // Uma execução com apenas um ciclo.
    config.max_cycles = 1;

    std::mt19937_64 rng1(42);

    Solution result_one_cycle = solve(instance, config, rng1);

    validate_solution(instance, result_one_cycle);

    // Outra execução com três ciclos.
    config.max_cycles = 3;

    std::mt19937_64 rng2(42);

    Solution result_three_cycles = solve(instance, config, rng2);

    validate_solution(instance, result_three_cycles);

    std::cout << "Custo com 1 ciclo: "
              << result_one_cycle.cost << '\n';

    std::cout << "Custo com 3 ciclos: "
              << result_three_cycles.cost << '\n';

    std::cout << "Diferentes quantidades de ciclos executadas!\n";
}

// Teste 3: verifica a rejeição de parâmetros inválidos.
void test_search_invalid_parameters() {
    std::cout << "\n=== TESTE 3: PARAMETROS INVALIDOS ===\n";

    Instance instance = create_instance();

    SearchConfig config = create_config();

    std::mt19937_64 rng(42);

    // Número de ciclos inválido.
    config.max_cycles = 0;

    bool rejected_cycles = false;

    try {
        solve(instance, config, rng);
    }
    catch (const std::invalid_argument&) {
        rejected_cycles = true;
    }

    check(
        rejected_cycles,
        "Numero de ciclos igual a zero deveria ser rejeitado."
    );

    // Tempo máximo inválido.
    config = create_config();
    config.max_execution_time = 0.0;

    bool rejected_time = false;

    try {
        solve(instance, config, rng);
    }
    catch (const std::invalid_argument&) {
        rejected_time = true;
    }

    check(
        rejected_time,
        "Tempo maximo igual a zero deveria ser rejeitado."
    );

    // Tempo máximo negativo.
    config = create_config();
    config.max_execution_time = -1.0;

    bool rejected_negative_time = false;

    try {
        solve(instance, config, rng);
    }
    catch (const std::invalid_argument&) {
        rejected_negative_time = true;
    }

    check(
        rejected_negative_time,
        "Tempo maximo negativo deveria ser rejeitado."
    );

    std::cout << "Parametros invalidos rejeitados corretamente!\n";
}

// Teste 4: verifica o comportamento com um tempo muito curto.
void test_search_time_limit() {
    std::cout << "\n=== TESTE 4: LIMITE DE TEMPO CURTO ===\n";

    Instance instance = create_instance();

    SearchConfig config = create_config();

    // Prazo tão curto que a busca provavelmente não iniciará
    // suas etapas de otimização.
    config.max_execution_time = 0.000001;

    std::mt19937_64 rng(42);

    auto start = std::chrono::steady_clock::now();

    Solution result = solve(instance, config, rng);

    auto end = std::chrono::steady_clock::now();

    double elapsed_seconds =
        std::chrono::duration<double>(end - start).count();

    validate_solution(instance, result);

    std::cout << "Custo retornado: " << result.cost << '\n';
    std::cout << "Tempo medido: " << elapsed_seconds << " segundos\n";

    std::cout << "[OK] Solucao valida retornada com prazo curto.\n";
}

// Teste 5: verifica que uma execução normal respeita a solução viável
// mesmo quando o algoritmo precisa interromper uma etapa por prazo.
void test_search_deadline_solution_validity() {
    std::cout << "\n=== TESTE 5: SOLUCAO VALIDA APOS INTERRUPCAO ===\n";

    Instance instance = create_instance();

    SearchConfig config = create_config();

    // O prazo pode encerrar a busca antes de todos os ciclos.
    config.max_execution_time = 0.001;

    std::mt19937_64 rng(42);

    Solution result = solve(instance, config, rng);

    validate_solution(instance, result);

    std::cout << "[OK] Busca interrompida retornou solucao viavel.\n";
}

// Executa todos os testes.
int main() {
    try {
        std::cout << "========================================\n";
        std::cout << "    TESTES: BUSCA HIBRIDA SA + TABU\n";
        std::cout << "========================================\n";

        test_search_execution();
        test_search_different_cycles();
        test_search_invalid_parameters();
        test_search_time_limit();
        test_search_deadline_solution_validity();

        std::cout << "\n========================================\n";
        std::cout << " TODOS OS TESTES PASSARAM!\n";
        std::cout << "========================================\n";
    }
    catch (const std::exception& e) {
        std::cerr << "\n" << e.what() << '\n';
        return 1;
    }

    return 0;
}