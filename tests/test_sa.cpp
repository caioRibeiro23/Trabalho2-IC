#include "search.hpp"
#include "solution.hpp"

#include <cmath>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// Lança uma exceção quando uma condição do teste falha.
void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("FALHA: " + message);
    }
}

// Cria um prazo de 60 segundos para os testes.
SearchDeadline create_deadline() {
    return std::chrono::steady_clock::now() + std::chrono::seconds(60);
}

// Cria uma instância pequena para o teste.
Instance create_test_instance() {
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

    for (int i = 0; i <= instance.num_clients; ++i) {
        for (int j = 0; j <= instance.num_clients; ++j) {
            if (i != j) {
                instance.costs[i][j] = std::abs(i - j) * 10 + 1;
            }
        }
    }

    return instance;
}

// Cria uma solução inicial viável.
Solution create_initial_solution(const Instance& instance) {
    Solution solution;

    solution.routes = {
        {1, 2},
        {5, 6}
    };

    solution.unvisited = {3, 4, 7, 8};
    solution.loads = {4, 6};
    solution.cost = total_cost(instance, solution.routes);

    return solution;
}

// Cria uma solução inicial inviável por excesso de capacidade.
Solution create_infeasible_solution(const Instance& instance) {
    Solution solution;

    solution.routes = {
        {1, 2, 5, 6},
        {}
    };

    solution.unvisited = {3, 4, 7, 8};
    solution.loads = {10, 0};
    solution.cost = total_cost(instance, solution.routes);

    return solution;
}

// Verifica se todas as rotas respeitam a capacidade.
bool check_capacity(const Instance& instance, const Solution& solution) {
    for (const auto& route : solution.routes) {
        int load = 0;

        for (int customer : route) {
            int family = instance.client_family[customer];
            load += instance.family_demands[family];
        }

        if (load > instance.capacity) {
            return false;
        }
    }

    return true;
}

// Verifica se a quantidade de clientes visitados por família está correta.
bool check_family_visits(
    const Instance& instance,
    const Solution& solution
) {
    std::vector<int> visits(instance.num_families, 0);

    for (const auto& route : solution.routes) {
        for (int customer : route) {
            int family = instance.client_family[customer];
            visits[family]++;
        }
    }

    return visits == instance.required_visits;
}

// Verifica se nenhum cliente foi visitado mais de uma vez
// e se os clientes não visitados estão corretamente registrados.
bool check_customers(
    const Instance& instance,
    const Solution& solution
) {
    std::vector<int> occurrences(instance.num_clients + 1, 0);

    for (const auto& route : solution.routes) {
        for (int customer : route) {
            if (customer < 1 || customer > instance.num_clients) {
                return false;
            }

            occurrences[customer]++;
        }
    }

    for (int customer : solution.unvisited) {
        if (customer < 1 || customer > instance.num_clients) {
            return false;
        }

        occurrences[customer]++;
    }

    for (int customer = 1; customer <= instance.num_clients; ++customer) {
        if (occurrences[customer] != 1) {
            return false;
        }
    }

    return true;
}

void test_sa_repair() {
    std::cout << "\n=== TESTE: REPARACAO DE SOLUCAO INVIAVEL ===\n";

    Instance instance = create_test_instance();
    Solution initial = create_infeasible_solution(instance);

    std::cout << "Custo inicial: " << initial.cost << '\n';

    check(
        !check_capacity(instance, initial),
        "A solucao inicial deveria ser inviavel."
    );

    std::cout << "[OK] Solucao inicial identificada como inviavel.\n";

    std::mt19937_64 rng(42);

    Solution result = sa_stage(
        instance,
        initial,
        100.0,
        0.95,
        0.01,
        500,
        rng,
        create_deadline()
    );

    std::cout << "Custo final: " << result.cost << '\n';

    check(
        check_capacity(instance, result),
        "O SA nao conseguiu reparar a capacidade dos veiculos."
    );

    std::cout << "[OK] Capacidade dos veiculos reparada.\n";

    check(
        check_family_visits(instance, result),
        "Quantidade de visitas por familia foi alterada."
    );

    std::cout << "[OK] Quantidade de visitas por familia preservada.\n";

    check(
        check_customers(instance, result),
        "Existem clientes duplicados ou ausentes."
    );

    std::cout << "[OK] Clientes visitados e nao visitados consistentes.\n";

    double calculated_cost = total_cost(instance, result.routes);

    check(
        std::abs(result.cost - calculated_cost) < 0.000001,
        "O custo armazenado nao corresponde ao custo das rotas."
    );

    std::cout << "[OK] Custo total calculado corretamente.\n";

    std::cout << "TESTE DE REPARACAO PASSOU!\n";
}

void test_sa_optimization() {
    std::cout << "\n=== TESTE: OTIMIZACAO DE SOLUCAO VIAVEL ===\n";

    Instance instance = create_test_instance();
    Solution initial = create_initial_solution(instance);

    check(
        check_capacity(instance, initial),
        "A solucao inicial deveria ser viavel."
    );

    std::mt19937_64 rng(42);

    Solution result = sa_stage(
        instance,
        initial,
        100.0,
        0.95,
        0.01,
        500,
        rng,
        create_deadline()
    );

    std::cout << "Custo inicial: " << initial.cost << '\n';
    std::cout << "Custo final: " << result.cost << '\n';

    check(
        check_capacity(instance, result),
        "Uma ou mais rotas ultrapassaram a capacidade."
    );

    check(
        check_family_visits(instance, result),
        "Quantidade de visitas por familia incorreta."
    );

    check(
        check_customers(instance, result),
        "Existem clientes duplicados ou ausentes."
    );

    double calculated_cost = total_cost(instance, result.routes);

    check(
        std::abs(result.cost - calculated_cost) < 0.000001,
        "Custo total calculado incorretamente."
    );

    check(
        result.cost <= initial.cost,
        "A melhor solucao e pior que a inicial."
    );

    std::cout << "[OK] Otimizacao de solucao viavel.\n";
}

void test_sa_expired_deadline() {
    std::cout << "\n=== TESTE: SA COM PRAZO EXPIRADO ===\n";

    Instance instance = create_test_instance();
    Solution initial = create_initial_solution(instance);

    std::mt19937_64 rng(42);

    // O prazo já expirou antes do início do SA.
    SearchDeadline deadline =
        std::chrono::steady_clock::now() - std::chrono::seconds(1);

    Solution result = sa_stage(
        instance,
        initial,
        100.0,
        0.95,
        0.01,
        500,
        rng,
        deadline
    );

    // Como não há tempo para executar iterações,
    // o SA deve retornar a melhor solução já conhecida.
    check(
        std::abs(result.cost - initial.cost) < 0.000001,
        "O SA nao retornou a solucao inicial com prazo expirado."
    );

    check(
        check_capacity(instance, result),
        "A solucao retornada com prazo expirado e inviavel."
    );

    check(
        check_family_visits(instance, result),
        "A quantidade de visitas por familia foi alterada."
    );

    check(
        check_customers(instance, result),
        "A solucao retornada possui clientes duplicados ou ausentes."
    );

    std::cout << "[OK] SA respeitou o prazo expirado.\n";
}

int main() {
    try {
        std::cout << "=== TESTES UNITARIOS: SIMULATED ANNEALING ===\n";

        test_sa_optimization();
        test_sa_repair();
        test_sa_expired_deadline();

        std::cout << "\nTODOS OS TESTES PASSARAM!\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "\n" << error.what() << '\n';
        return 1;
    }
}