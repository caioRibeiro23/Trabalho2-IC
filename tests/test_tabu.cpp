#include "search.hpp"
#include "solution.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <chrono>

SearchDeadline create_deadline() {
    return std::chrono::steady_clock::now()
        + std::chrono::seconds(60);
}

// Lança uma exceção quando uma condição do teste falha.
void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("FALHA: " + message);
    }
}

// Cria uma instância artificial para os testes.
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

    // Depósito = 0.
    // Clientes 1..4 pertencem à família 0.
    // Clientes 5..8 pertencem à família 1.
    instance.client_family = {
        -1,
        0, 0, 0, 0,
        1, 1, 1, 1
    };

    // Cria uma matriz de custos artificial.
    instance.costs.resize(
        instance.num_clients + 1,
        std::vector<int>(instance.num_clients + 1, 0)
    );

    for (int i = 0; i <= instance.num_clients; ++i) {
        for (int j = 0; j <= instance.num_clients; ++j) {
            if (i != j) {
                instance.costs[i][j] = std::abs(i - j) * 10 + 1;
            }
        }
    }

    return instance;
}

// Cria uma solução inicial viável, mas que pode ser melhorada.
Solution create_initial_solution(const Instance& instance) {
    Solution solution;

    solution.routes = {
        {3, 4},
        {7, 8}
    };

    solution.unvisited = {
        1, 2, 5, 6
    };

    solution.loads = {
        4, 6
    };

    solution.cost = total_cost(instance, solution.routes);

    return solution;
}

// Calcula a carga de uma rota.
int calculate_load(
    const Instance& instance,
    const std::vector<int>& route
) {
    int load = 0;

    for (int customer : route) {
        int family = instance.client_family[customer];
        load += instance.family_demands[family];
    }

    return load;
}

// Verifica se todas as rotas respeitam a capacidade.
bool is_feasible(
    const Instance& instance,
    const Solution& solution
) {
    for (const auto& route : solution.routes) {
        if (calculate_load(instance, route) > instance.capacity) {
            return false;
        }
    }

    return true;
}

// Verifica se a solução mantém todas as restrições do problema.
void validate_solution(
    const Instance& instance,
    const Solution& solution
) {
    // Verifica a quantidade de rotas.
    check(
        static_cast<int>(solution.routes.size()) == instance.num_vehicles,
        "Quantidade de rotas diferente da quantidade de veículos."
    );

    // Verifica a quantidade de cargas armazenadas.
    check(
        solution.loads.size() == solution.routes.size(),
        "Quantidade de cargas inconsistente."
    );

    std::vector<bool> visited(instance.num_clients + 1, false);

    std::vector<int> family_visits(instance.num_families, 0);

    // Percorre todas as rotas.
    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {

        int calculated_load = 0;

        for (int customer : solution.routes[r]) {

            check(
                customer >= 1 && customer <= instance.num_clients,
                "Cliente possui identificador inválido."
            );

            check(
                !visited[customer],
                "Cliente duplicado nas rotas."
            );

            visited[customer] = true;

            int family = instance.client_family[customer];

            family_visits[family]++;

            calculated_load += instance.family_demands[family];
        }

        // Verifica a carga armazenada.
        check(
            solution.loads[r] == calculated_load,
            "Carga armazenada diferente da carga calculada."
        );

        // Verifica a capacidade.
        check(
            calculated_load <= instance.capacity,
            "Veículo ultrapassou a capacidade."
        );
    }

    // Verifica a quantidade de visitas por família.
    for (int f = 0; f < instance.num_families; ++f) {
        check(
            family_visits[f] == instance.required_visits[f],
            "Quantidade de visitas incorreta na família " +
                std::to_string(f) + "."
        );
    }

    // Verifica a lista de clientes não visitados.
    std::vector<bool> unvisited_seen(
        instance.num_clients + 1, false
    );

    for (int customer : solution.unvisited) {

        check(
            customer >= 1 && customer <= instance.num_clients,
            "Cliente não visitado possui identificador inválido."
        );

        check(
            !visited[customer],
            "Cliente aparece nas rotas e na lista unvisited."
        );

        check(
            !unvisited_seen[customer],
            "Cliente duplicado na lista unvisited."
        );

        unvisited_seen[customer] = true;
    }

    // Todo cliente deve estar visitado ou não visitado.
    for (int customer = 1; customer <= instance.num_clients; ++customer) {
        check(
            visited[customer] || unvisited_seen[customer],
            "Cliente desapareceu da solução."
        );
    }

    // Verifica se o custo armazenado está correto.
    double calculated_cost = total_cost(instance, solution.routes);

    check(
        std::abs(solution.cost - calculated_cost) < 1e-9,
        "Custo armazenado diferente do custo calculado."
    );
}

// ============================================================
// TESTE 1: OTIMIZAÇÃO
// ============================================================

void test_tabu_optimization() {
    std::cout << "\n=== TESTE 1: OTIMIZACAO ===\n";

    Instance instance = create_instance();

    Solution initial = create_initial_solution(instance);

    check(
        is_feasible(instance, initial),
        "A solucao inicial deveria ser viavel."
    );

    std::cout << "Custo inicial: " << initial.cost << '\n';

    // Executa a Busca Tabu.
    Solution result = tabu_stage(
        instance,
        initial,
        5,          // Tabu tenure
        200,        // Maximo de iteracoes
        40,         // Limite de estagnacao
        initial,
        create_deadline()     // Melhor solucao global conhecida
    );

    std::cout << "Custo final: " << result.cost << '\n';

    // Verifica todas as restrições.
    validate_solution(instance, result);

    // A melhor solução não pode ser pior que a inicial.
    check(
        result.cost <= initial.cost,
        "A melhor solucao retornada ficou pior que a inicial."
    );

    // Nesta instância, esperamos encontrar uma melhoria.
    check(
        result.cost < initial.cost,
        "A Busca Tabu nao conseguiu melhorar a solucao inicial."
    );

    std::cout << "Teste de otimizacao passou!\n";
}

// ============================================================
// TESTE 2: PRESERVAÇÃO DAS RESTRIÇÕES
// ============================================================

void test_tabu_constraints() {
    std::cout << "\n=== TESTE 2: PRESERVACAO DAS RESTRICOES ===\n";

    Instance instance = create_instance();

    Solution initial = create_initial_solution(instance);


    Solution result = tabu_stage(
        instance,
        initial,
        5,
        200,
        40,
        initial,
        create_deadline()
    );

    // Verifica capacidade, famílias, clientes, cargas e custo.
    validate_solution(instance, result);

    check(
        is_feasible(instance, result),
        "A solucao final deveria respeitar a capacidade."
    );

    std::cout << "Capacidade respeitada.\n";
    std::cout << "Visitas por familia preservadas.\n";
    std::cout << "Nenhum cliente duplicado.\n";
    std::cout << "Lista unvisited consistente.\n";
    std::cout << "Cargas e custos consistentes.\n";

    std::cout << "Teste de restricoes passou!\n";
}

// ============================================================
// TESTE 3: PARÂMETROS INVÁLIDOS
// ============================================================

void test_tabu_invalid_parameters() {
    std::cout << "\n=== TESTE 3: PARAMETROS INVALIDOS ===\n";

    Instance instance = create_instance();

    Solution initial = create_initial_solution(instance);

    // Testa tenure inválido.
    bool tenure_error = false;

    try {
        tabu_stage(instance, initial, 0, 100, 20, initial,create_deadline());
    }
    catch (const std::invalid_argument&) {
        tenure_error = true;
    }

    check(
        tenure_error,
        "A Busca Tabu deveria rejeitar tenure igual a zero."
    );

    // Testa máximo de iterações inválido.
    bool iterations_error = false;

    try {
        tabu_stage(instance, initial, 5, 0, 20, initial,create_deadline());
    }
    catch (const std::invalid_argument&) {
        iterations_error = true;
    }

    check(
        iterations_error,
        "A Busca Tabu deveria rejeitar max_iterations igual a zero."
    );

    // Testa limite de estagnação inválido.
    bool stagnant_error = false;

    try {
        tabu_stage(instance, initial, 5, 100, 0, initial,create_deadline());
    }
    catch (const std::invalid_argument&) {
        stagnant_error = true;
    }

    check(
        stagnant_error,
        "A Busca Tabu deveria rejeitar stagnant_limit igual a zero."
    );

    std::cout << "Todos os parametros invalidos foram rejeitados.\n";
    std::cout << "Teste de parametros passou!\n";
}

// ============================================================
// TESTE 4: SOLUÇÃO INICIAL INVIÁVEL
// ============================================================

void test_tabu_infeasible_solution() {
    std::cout << "\n=== TESTE 4: SOLUCAO INVIAVEL ===\n";

    Instance instance = create_instance();

    Solution initial;

    // Todos os clientes selecionados estão na primeira rota.
    // A carga total é 10, mas a capacidade é 8.
    initial.routes = {
        {1, 2, 5, 6},
        {}
    };

    initial.unvisited = {
        3, 4, 7, 8
    };

    initial.loads = {
        10, 0
    };

    initial.cost = total_cost(instance, initial.routes);

    check(
        !is_feasible(instance, initial),
        "A solucao deveria ser inviavel."
    );

    bool exception_thrown = false;

    try {
        tabu_stage(
            instance,
            initial,
            5,
            100,
            20,
            initial,
            create_deadline()
        );
    }
    catch (const std::invalid_argument&) {
        exception_thrown = true;
    }

    check(
        exception_thrown,
        "A Busca Tabu deveria rejeitar uma solucao inicial inviavel."
    );

    std::cout << "Solucao inicial inviavel rejeitada corretamente.\n";
    std::cout << "Teste de solucao inviavel passou!\n";
}

// ============================================================
// TESTE 5: PRAZO EXPIRADO
// ============================================================

void test_tabu_expired_deadline() {
    std::cout << "\n=== TESTE 5: PRAZO EXPIRADO ===\n";

    Instance instance = create_instance();

    Solution initial = create_initial_solution(instance);

    // Cria um prazo que já terminou.
    SearchDeadline deadline =
        std::chrono::steady_clock::now()
        - std::chrono::seconds(1);

    Solution result = tabu_stage(
        instance,
        initial,
        5,
        200,
        40,
        initial,
        deadline
    );

    // Sem tempo disponível, deve retornar a solução inicial.
    check(
        result.cost == initial.cost,
        "A Busca Tabu deveria retornar a solucao inicial "
        "quando o prazo ja estivesse expirado."
    );

    validate_solution(instance, result);

    std::cout << "Prazo expirado identificado corretamente.\n";
    std::cout << "Solucao inicial retornada sem alteracoes.\n";

    std::cout << "Teste de prazo expirado passou!\n";
}

// ============================================================
// MAIN
// ============================================================

int main() {
    try {
        std::cout << "========================================\n";
        std::cout << "    TESTES UNITARIOS: BUSCA TABU\n";
        std::cout << "========================================\n";

        test_tabu_optimization();

        test_tabu_constraints();

        test_tabu_invalid_parameters();

        test_tabu_infeasible_solution();

        test_tabu_expired_deadline();

        std::cout << "\n========================================\n";
        std::cout << " TODOS OS TESTES PASSARAM!\n";
        std::cout << "========================================\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "\n" << error.what() << '\n';
        return 1;
    }
}
