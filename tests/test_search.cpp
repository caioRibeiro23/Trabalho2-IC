#include "search.hpp"
#include "instance.hpp"
#include "solution.hpp"
#include "validation.hpp"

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