
#include "instance.hpp"
#include "solution.hpp"
#include "constructive.hpp"
#include "visualization.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

// Interrompe o teste caso alguma restrição seja violada.
void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("FALHA: " + message);
    }
}

// Cria uma instância pequena para testar a construção gulosa.
Instance create_test_instance() {
    Instance instance;

    instance.num_clients = 6;
    instance.num_families = 2;
    instance.total_required_visits = 4;
    instance.num_vehicles = 2;
    instance.capacity = 2;

    // Cada família possui 3 clientes.
    instance.family_sizes = {3, 3};

    // Devem ser selecionados 2 clientes de cada família.
    instance.required_visits = {2, 2};

    // Cada cliente possui demanda 1.
    instance.family_demands = {1, 1};

    // Clientes 1, 2 e 3 pertencem à família 0.
    // Clientes 4, 5 e 6 pertencem à família 1.
    instance.client_family = {
        -1, // Depósito
         0, 0, 0,
         1, 1, 1
    };

    // Matriz de custos (depósito + 6 clientes).
    instance.costs.resize(7, std::vector<int>(7, 0));

    for (int i = 0; i <= instance.num_clients; ++i) {
        for (int j = 0; j <= instance.num_clients; ++j) {
            if (i != j) {
                instance.costs[i][j] = std::abs(i - j) + 1;
            }
        }
    }

    return instance;
}

// Verifica todas as restrições da solução.
void validate_solution(
    const Instance& instance,
    const Solution& solution
) {
    std::cout << "\nVerificando restricoes...\n";

    // 1. Deve possuir exatamente K rotas.
    check(
        static_cast<int>(solution.routes.size()) ==
            instance.num_vehicles,
        "Quantidade de rotas diferente de K."
    );

    // 2. Deve possuir uma carga registrada para cada rota.
    check(
        static_cast<int>(solution.loads.size()) ==
            instance.num_vehicles,
        "Quantidade de cargas diferente de K."
    );

    // Registra quais clientes foram encontrados nas rotas.
    std::vector<bool> visited(instance.num_clients + 1, false);

    // Conta quantos clientes de cada família foram selecionados.
    std::vector<int> family_visits(instance.num_families, 0);

    // 3. Verifica cada rota.
    for (int r = 0; r < instance.num_vehicles; ++r) {

        const auto& route = solution.routes[r];

        // Todas as rotas devem possuir pelo menos um cliente.
        check(
            !route.empty(),
            "A rota " + std::to_string(r) + " esta vazia."
        );

        int calculated_load = 0;

        for (int client : route) {

            // O cliente deve possuir índice válido.
            check(
                client >= 1 && client <= instance.num_clients,
                "Cliente com indice invalido encontrado."
            );

            // Um cliente não pode aparecer em mais de uma rota.
            check(
                !visited[client],
                "Cliente " + std::to_string(client) +
                    " aparece mais de uma vez."
            );

            visited[client] = true;

            // Identifica a família do cliente.
            int family = instance.client_family[client];

            check(
                family >= 0 && family < instance.num_families,
                "Cliente pertence a uma familia invalida."
            );

            family_visits[family]++;

            // Soma a demanda do cliente à carga da rota.
            calculated_load += instance.family_demands[family];
        }

        // 4. A carga armazenada deve corresponder à carga calculada.
        check(
            solution.loads[r] == calculated_load,
            "Carga registrada incorreta na rota " +
                std::to_string(r) + "."
        );

        // 5. A rota não pode ultrapassar a capacidade.
        check(
            calculated_load <= instance.capacity,
            "Capacidade excedida na rota " + std::to_string(r) + "."
        );
    }

    // 6. Cada família deve ter exatamente a quantidade de visitas exigida.
    for (int family = 0; family < instance.num_families; ++family) {

        check(
            family_visits[family] ==
                instance.required_visits[family],
            "Quantidade incorreta de clientes selecionados na familia " +
                std::to_string(family) + "."
        );
    }

    // 7. Verifica os clientes não visitados.
    std::vector<bool> listed_as_unvisited(
        instance.num_clients + 1,
        false
    );

    for (int client : solution.unvisited) {

        check(
            client >= 1 && client <= instance.num_clients,
            "Cliente invalido na lista de nao visitados."
        );

        check(
            !visited[client],
            "Cliente visitado tambem aparece como nao visitado."
        );

        check(
            !listed_as_unvisited[client],
            "Cliente repetido na lista de nao visitados."
        );

        listed_as_unvisited[client] = true;
    }

    // Todo cliente deve estar visitado ou na lista de não visitados.
    for (int client = 1; client <= instance.num_clients; ++client) {

        check(
            visited[client] || listed_as_unvisited[client],
            "Cliente " + std::to_string(client) +
                " nao foi visitado nem registrado como nao visitado."
        );
    }

    // 8. Verifica o custo total.
    double calculated_cost = total_cost(instance, solution.routes);

    check(
        std::abs(solution.cost - calculated_cost) < 0.000001,
        "Custo total armazenado incorretamente."
    );

    std::cout << "Todas as restricoes foram respeitadas!\n";
}

int main() {
    try {
        Instance instance = create_test_instance();

        std::cout << "Construindo solucao gulosa...\n";

        Solution solution = build_initial(instance);

        // Exporta as rotas para visualização
        export_routes_dot(
            instance,
            solution,
            "views/rotas.dot"
        );

        std::cout << "Arquivo de visualizacao gerado: views/rotas.dot\n";

        // Exibe as rotas construídas.
        std::cout << "\n=== SOLUCAO CONSTRUIDA ===\n";

        for (int r = 0; r < instance.num_vehicles; ++r) {

            std::cout << "Rota " << r + 1 << ": 0 -> ";

            for (int client : solution.routes[r]) {
                std::cout << client << " -> ";
            }

            std::cout << "0";

            std::cout << "\nCarga: "
                      << solution.loads[r]
                      << "/" << instance.capacity << "\n";

            std::cout << "Custo: "
                      << route_cost(instance, solution.routes[r])
                      << "\n\n";
        }

        std::cout << "Clientes nao visitados: ";

        for (int client : solution.unvisited) {
            std::cout << client << " ";
        }

        std::cout << "\nCusto total: " << solution.cost << "\n";

        // Executa as verificações.
        validate_solution(instance, solution);

        std::cout << "\nTESTE CONCLUIDO COM SUCESSO!\n";

        return 0;
    }
    catch (const std::exception& error) {

        std::cerr << "\n" << error.what() << "\n";
        std::cerr << "TESTE FALHOU!\n";

        return 1;
    }
}
