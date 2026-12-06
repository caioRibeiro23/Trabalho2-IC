#include "constructive.hpp"

#include <algorithm>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

// Representa uma possibilidade de inserção de um cliente.
struct Insertion {
    int client = -1;
    int route = -1;
    int position = -1;
    double delta = 0.0;
    bool found = false;
};

// Calcula o custo adicional de inserir um cliente em determinada posição.
double insertion_cost(
    const Instance& instance,
    const std::vector<int>& route,
    int client,
    int position
) {
    int previous = 0;
    int next = 0;

    if (position > 0) {
        previous = route[position - 1];
    }

    if (position < static_cast<int>(route.size())) {
        next = route[position];
    }

    return instance.costs[previous][client]
         + instance.costs[client][next]
         - instance.costs[previous][next];
}

// Encontra a inserção de menor custo adicional que respeita a capacidade.
Insertion find_best_insertion(
    const Instance& instance,
    const Solution& solution,
    const std::vector<int>& family_clients,
    const std::vector<bool>& selected,
    int family,
    int restricted_route = -1
) {
    Insertion best;

    const int demand = instance.family_demands[family];

    for (int client : family_clients) {

        if (selected[client]) {
            continue;
        }

        for (int r = 0; r < instance.num_vehicles; ++r) {

            // Se uma rota específica foi solicitada, ignora as outras.
            if (restricted_route != -1 && r != restricted_route) {
                continue;
            }

            // Verifica se a inserção respeita a capacidade.
            if (solution.loads[r] + demand > instance.capacity) {
                continue;
            }

            const auto& route = solution.routes[r];

            // Testa todas as posições possíveis da rota.
            for (int position = 0;
                 position <= static_cast<int>(route.size());
                 ++position) {

                double delta = insertion_cost(
                    instance,
                    route,
                    client,
                    position
                );

                if (!best.found || delta < best.delta) {
                    best.client = client;
                    best.route = r;
                    best.position = position;
                    best.delta = delta;
                    best.found = true;
                }
            }
        }
    }

    return best;
}

// Encontra a rota com maior capacidade disponível.
int find_route_with_most_slack(const Solution& solution) {
    int best_route = 0;
    int greatest_slack = -1;

    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {

        int slack = solution.loads[r];

        // Quanto menor a carga, maior a folga.
        if (r == 0 || slack < greatest_slack) {
            greatest_slack = slack;
            best_route = r;
        }
    }

    return best_route;
}

// Executa uma tentativa de construção para uma determinada ordem de famílias.
bool construct_with_order(
    const Instance& instance,
    const std::vector<std::vector<int>>& family_clients,
    const std::vector<int>& family_order,
    bool allow_overload,
    Solution& result
) {
    Solution solution;

    solution.routes.resize(instance.num_vehicles);
    solution.loads.assign(instance.num_vehicles, 0);
    solution.cost = 0.0;

    std::vector<bool> selected(instance.num_clients + 1, false);

    // Processa as famílias na ordem recebida.
    for (int family : family_order) {

        int visits = instance.required_visits[family];

        // Seleciona exatamente a quantidade de clientes exigida.
        for (int visit = 0; visit < visits; ++visit) {

            Insertion best = find_best_insertion(
                instance,
                solution,
                family_clients[family],
                selected,
                family
            );

            // Caso não exista inserção viável, verifica se podemos
            // utilizar a estratégia de sobrecarga.
            if (!best.found && allow_overload) {

                // Escolhe a rota com maior folga.
                int route = find_route_with_most_slack(solution);

                // Procura a melhor posição nessa rota,
                // mesmo que ultrapasse a capacidade.
                best = find_best_insertion(
                    instance,
                    solution,
                    family_clients[family],
                    selected,
                    family,
                    route
                );

                // A busca normal exige capacidade, portanto a
                // inserção acima precisa ser calculada sem essa restrição.
                if (!best.found) {
                    const int demand = instance.family_demands[family];

                    for (int client : family_clients[family]) {

                        if (selected[client]) {
                            continue;
                        }

                        const auto& route_clients = solution.routes[route];

                        for (int position = 0;
                             position <= static_cast<int>(route_clients.size());
                             ++position) {

                            double delta = insertion_cost(
                                instance,
                                route_clients,
                                client,
                                position
                            );

                            if (!best.found || delta < best.delta) {
                                best.client = client;
                                best.route = route;
                                best.position = position;
                                best.delta = delta;
                                best.found = true;
                            }
                        }
                    }
                }
            }

            // Se nem a estratégia de sobrecarga encontrou cliente,
            // essa tentativa não pode ser concluída.
            if (!best.found) {
                return false;
            }

            // Realiza a inserção.
            solution.routes[best.route].insert(
                solution.routes[best.route].begin() + best.position,
                best.client
            );

            solution.loads[best.route] += instance.family_demands[family];

            selected[best.client] = true;
        }
    }

    // Registra os clientes que não foram selecionados.
    for (int client = 1; client <= instance.num_clients; ++client) {
        if (!selected[client]) {
            solution.unvisited.push_back(client);
        }
    }

    // Calcula o custo total utilizando a função já implementada.
    solution.cost = total_cost(instance, solution.routes);

    result = solution;

    return true;
}

int total_excess(const Instance& instance, const Solution& solution) {
    int excess = 0;
    for (int load : solution.loads) {
        if (load > instance.capacity) {
            excess += load - instance.capacity;
        }
    }
    return excess;
}

} // namespace

Solution build_initial(const Instance& instance) {
    std::mt19937_64 rng(42);
    return build_initial(instance, rng);
}

Solution build_initial(const Instance& instance, std::mt19937_64& rng) {

    // Validações básicas da instância.
    if (instance.num_clients < 0 ||
        instance.num_families < 0 ||
        instance.num_vehicles <= 0 ||
        instance.capacity < 0) {
        throw std::invalid_argument("Parametros invalidos da instancia.");
    }

    if (static_cast<int>(instance.client_family.size()) !=
        instance.num_clients + 1) {
        throw std::invalid_argument("Mapeamento de familias invalido.");
    }

    if (static_cast<int>(instance.required_visits.size()) !=
            instance.num_families ||
        static_cast<int>(instance.family_demands.size()) !=
            instance.num_families) {
        throw std::invalid_argument("Dados das familias invalidos.");
    }

    if (static_cast<int>(instance.costs.size()) !=
        instance.num_clients + 1) {
        throw std::invalid_argument("Matriz de custos invalida.");
    }

    // Organiza os clientes em suas respectivas famílias.
    std::vector<std::vector<int>> family_clients(instance.num_families);

    for (int client = 1; client <= instance.num_clients; ++client) {

        int family = instance.client_family[client];

        if (family < 0 || family >= instance.num_families) {
            throw std::invalid_argument("Cliente com familia invalida.");
        }

        family_clients[family].push_back(client);
    }

    // Verifica se a quantidade de visitas solicitada é possível.
    for (int family = 0; family < instance.num_families; ++family) {

        if (instance.required_visits[family] < 0 ||
            instance.required_visits[family] >
                static_cast<int>(family_clients[family].size())) {
            throw std::invalid_argument(
                "Quantidade de visitas invalida para uma familia."
            );
        }

        if (instance.family_demands[family] < 0) {
            throw std::invalid_argument("Demanda negativa.");
        }
    }

    // Cria a ordem inicial das famílias.
    std::vector<int> original_order(instance.num_families);

    std::iota(original_order.begin(), original_order.end(), 0);

    // Gera diferentes ordens para tentar encontrar uma solução viável.
    std::vector<std::vector<int>> orders;

    orders.push_back(original_order);

    // Prioriza famílias com maior demanda total.
    std::vector<int> by_total_demand = original_order;

    std::stable_sort(
        by_total_demand.begin(),
        by_total_demand.end(),
        [&](int a, int b) {
            int demand_a =
                instance.required_visits[a] * instance.family_demands[a];

            int demand_b =
                instance.required_visits[b] * instance.family_demands[b];

            return demand_a > demand_b;
        }
    );

    orders.push_back(by_total_demand);

    // Prioriza famílias com maior demanda por cliente.
    std::vector<int> by_individual_demand = original_order;

    std::stable_sort(
        by_individual_demand.begin(),
        by_individual_demand.end(),
        [&](int a, int b) {
            return instance.family_demands[a] >
                   instance.family_demands[b];
        }
    );

    orders.push_back(by_individual_demand);

    // Adiciona algumas ordens aleatórias para diversificar as tentativas.
    for (int attempt = 0; attempt < 10; ++attempt) {

        std::vector<int> shuffled = original_order;

        std::shuffle(
            shuffled.begin(),
            shuffled.end(),
            rng
        );

        orders.push_back(shuffled);
    }

    // Remove ordens repetidas.
    std::vector<std::vector<int>> unique_orders;

    for (const auto& order : orders) {

        if (std::find(
                unique_orders.begin(),
                unique_orders.end(),
                order
            ) == unique_orders.end()) {

            unique_orders.push_back(order);
        }
    }

    // Entre as ordens que cabem em Q, fica a de menor custo.
    bool found_feasible = false;
    double best_cost = 0.0;
    Solution best_feasible;

    for (const auto& order : unique_orders) {
        Solution candidate;
        if (!construct_with_order(
                instance,
                family_clients,
                order,
                false,
                candidate
            )) {
            continue;
        }

        if (!found_feasible || candidate.cost < best_cost) {
            found_feasible = true;
            best_cost = candidate.cost;
            best_feasible = candidate;
        }
    }

    if (found_feasible) {
        return best_feasible;
    }

    // Se nenhuma ordem coube, fica a de menor excesso.
    bool found = false;
    int best_excess = 0;
    Solution best_overload;

    for (const auto& order : unique_orders) {
        Solution candidate;
        if (!construct_with_order(
                instance,
                family_clients,
                order,
                true,
                candidate
            )) {
            continue;
        }

        const int excess = total_excess(instance, candidate);
        if (!found || excess < best_excess) {
            found = true;
            best_excess = excess;
            best_overload = candidate;
        }
    }

    if (found) {
        return best_overload;
    }

    throw std::runtime_error(
        "Nao foi possivel construir uma solucao inicial."
    );
}
