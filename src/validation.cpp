#include "validation.hpp"

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

void validate_solution(
    const Instance& instance,
    const Solution& solution
) {
    // 1. Verifica a quantidade de rotas.
    if (static_cast<int>(solution.routes.size()) != instance.num_vehicles) {
        throw std::runtime_error(
            "Quantidade de rotas diferente da quantidade de veiculos."
        );
    }

    // 2. Verifica se existe uma carga armazenada para cada rota.
    if (solution.loads.size() != solution.routes.size()) {
        throw std::runtime_error(
            "Quantidade de cargas diferente da quantidade de rotas."
        );
    }

    // Guarda quantas vezes cada familia foi visitada.
    std::vector<int> family_visits(instance.num_families, 0);

    // Marca os clientes que aparecem nas rotas.
    std::vector<bool> visited(instance.num_clients + 1, false);

    double calculated_cost = 0.0;

    // 3. Valida cada rota.
    for (std::size_t r = 0; r < solution.routes.size(); ++r) {
        const auto& route = solution.routes[r];

        // Todas as rotas devem possuir pelo menos um cliente.
        if (route.empty()) {
            throw std::runtime_error(
                "A rota " + std::to_string(r + 1) + " esta vazia."
            );
        }

        int calculated_load = 0;

        // Percorre os clientes da rota.
        for (int client : route) {

            // Verifica se o identificador do cliente é válido.
            if (client < 1 || client > instance.num_clients) {
                throw std::runtime_error(
                    "Cliente com identificador invalido na rota " +
                    std::to_string(r + 1) + "."
                );
            }

            // Um cliente não pode aparecer em mais de uma rota.
            if (visited[client]) {
                throw std::runtime_error(
                    "Cliente " + std::to_string(client) +
                    " aparece mais de uma vez nas rotas."
                );
            }

            visited[client] = true;

            // Descobre a família do cliente.
            int family = instance.client_family[client];

            if (family < 0 || family >= instance.num_families) {
                throw std::runtime_error(
                    "Familia invalida para o cliente " +
                    std::to_string(client) + "."
                );
            }

            // Atualiza a quantidade de visitas da família.
            family_visits[family]++;

            // Soma a demanda do cliente à carga da rota.
            calculated_load += instance.family_demands[family];
        }

        // 4. Verifica se a carga armazenada está correta.
        if (calculated_load != solution.loads[r]) {
            throw std::runtime_error(
                "Carga armazenada incorreta na rota " +
                std::to_string(r + 1) + "."
            );
        }

        // 5. Verifica a capacidade do veículo.
        if (calculated_load > instance.capacity) {
            throw std::runtime_error(
                "Capacidade excedida na rota " +
                std::to_string(r + 1) + "."
            );
        }

        // Acumula o custo da rota.
        calculated_cost += route_cost(instance, route);
    }

    // 6. Verifica a quantidade de visitas de cada família.
    for (int family = 0; family < instance.num_families; ++family) {
        if (family_visits[family] != instance.required_visits[family]) {
            throw std::runtime_error(
                "Quantidade incorreta de visitas para a familia " +
                std::to_string(family) + ". Esperado: " +
                std::to_string(instance.required_visits[family]) +
                ", encontrado: " +
                std::to_string(family_visits[family]) + "."
            );
        }
    }

    // 7. Verifica a lista de clientes não visitados.
    std::vector<bool> listed_as_unvisited(
        instance.num_clients + 1,
        false
    );

    for (int client : solution.unvisited) {

        if (client < 1 || client > instance.num_clients) {
            throw std::runtime_error(
                "Cliente com identificador invalido na lista de nao visitados."
            );
        }

        // Não pode haver clientes repetidos na lista.
        if (listed_as_unvisited[client]) {
            throw std::runtime_error(
                "Cliente " + std::to_string(client) +
                " aparece repetido na lista de nao visitados."
            );
        }

        listed_as_unvisited[client] = true;

        // Um cliente não pode estar visitado e não visitado ao mesmo tempo.
        if (visited[client]) {
            throw std::runtime_error(
                "Cliente " + std::to_string(client) +
                " aparece nas rotas e na lista de nao visitados."
            );
        }
    }

    // 8. Verifica se todos os clientes estão classificados.
    for (int client = 1; client <= instance.num_clients; ++client) {
        if (!visited[client] && !listed_as_unvisited[client]) {
            throw std::runtime_error(
                "Cliente " + std::to_string(client) +
                " nao aparece nas rotas nem na lista de nao visitados."
            );
        }
    }

    // 9. Verifica se o custo armazenado corresponde ao custo calculado.
    const double tolerance = 1e-6;

    if (std::abs(calculated_cost - solution.cost) > tolerance) {
        throw std::runtime_error(
            "Custo armazenado inconsistente. Esperado: " +
            std::to_string(calculated_cost) +
            ", encontrado: " +
            std::to_string(solution.cost) + "."
        );
    }
}