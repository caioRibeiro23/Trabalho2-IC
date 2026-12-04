
#include "search.hpp"
#include "operators.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>
#include <chrono>

namespace {

// Representa a posição de um cliente dentro da solução.
struct CustomerPosition {
    int customer;
    int route;
    int index;
};

// Sorteia um inteiro entre min e max, inclusive.
int random_int(std::mt19937_64& rng, int min, int max) {
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(rng);
}

// Verifica se a solução respeita a capacidade de todos os veículos.
bool is_feasible(const Instance& instance, const Solution& solution) {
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

// Retorna a lista de clientes atualmente visitados e suas posições.
std::vector<CustomerPosition> get_customers(const Solution& solution) {
    std::vector<CustomerPosition> customers;

    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {
        const auto& route = solution.routes[r];

        for (int i = 0; i < static_cast<int>(route.size()); ++i) {
            customers.push_back({route[i], r, i});
        }
    }

    return customers;
}

// Gera um vizinho usando relocate.
MoveResult generate_relocate(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng
) {
    auto customers = get_customers(solution);

    if (customers.empty() || solution.routes.empty()) {
        return {false, Solution{}};
    }

    const auto& selected = customers[
        random_int(rng, 0, static_cast<int>(customers.size()) - 1)
    ];

    int route_from = selected.route;
    int route_to = random_int(
        rng, 0, static_cast<int>(solution.routes.size()) - 1
    );

    const auto& source = solution.routes[route_from];
    const auto& destination = solution.routes[route_to];

    // Não permite esvaziar uma rota.
    if (route_from != route_to && source.size() <= 1) {
        return {false, Solution{}};
    }

    // Na mesma rota, a posição é calculada depois da remoção.
    int max_position = static_cast<int>(destination.size());

    if (route_from == route_to) {
        max_position--;
    }

    if (max_position < 0) {
        return {false, Solution{}};
    }

    int position = random_int(rng, 0, max_position);

    return relocate(
        instance,
        solution,
        selected.customer,
        route_from,
        route_to,
        position
    );
}

// Gera um vizinho usando swap.
MoveResult generate_swap(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng
) {
    auto customers = get_customers(solution);

    if (customers.size() < 2) {
        return {false, Solution{}};
    }

    int first = random_int(
        rng, 0, static_cast<int>(customers.size()) - 1
    );

    int second = random_int(
        rng, 0, static_cast<int>(customers.size()) - 1
    );

    if (first == second) {
        return {false, Solution{}};
    }

    return swap(
        instance,
        solution,
        customers[first].customer,
        customers[second].customer
    );
}

// Gera um vizinho usando 2-opt.
MoveResult generate_two_opt(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng
) {
    std::vector<int> valid_routes;

    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {
        if (solution.routes[r].size() >= 2) {
            valid_routes.push_back(r);
        }
    }

    if (valid_routes.empty()) {
        return {false, Solution{}};
    }

    int route = valid_routes[
        random_int(rng, 0, static_cast<int>(valid_routes.size()) - 1)
    ];

    int route_size = static_cast<int>(solution.routes[route].size());

    int i = random_int(rng, 0, route_size - 2);
    int j = random_int(rng, i + 1, route_size - 1);

    return two_opt(instance, solution, route, i, j);
}

// Gera um vizinho usando in-out.
MoveResult generate_in_out(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng
) {
    auto customers = get_customers(solution);

    if (customers.empty() || solution.unvisited.empty()) {
        return {false, Solution{}};
    }

    const auto& selected = customers[
        random_int(rng, 0, static_cast<int>(customers.size()) - 1)
    ];

    int leaving = selected.customer;
    int family = instance.client_family[leaving];

    // Procura clientes não visitados que pertençam à mesma família.
    std::vector<int> possible_entering;

    for (int customer : solution.unvisited) {
        if (instance.client_family[customer] == family) {
            possible_entering.push_back(customer);
        }
    }

    if (possible_entering.empty()) {
        return {false, Solution{}};
    }

    int entering = possible_entering[
        random_int(rng, 0, static_cast<int>(possible_entering.size()) - 1)
    ];

    const auto& route = solution.routes[selected.route];

    int position = random_int(
        rng, 0, static_cast<int>(route.size()) - 1
    );

    return in_out(
        instance,
        solution,
        leaving,
        entering,
        selected.route,
        position
    );
}

// Escolhe aleatoriamente um dos quatro operadores.
MoveResult generate_neighbor(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng
) {
    int operation = random_int(rng, 0, 3);

    switch (operation) {
        case 0:
            return generate_relocate(instance, solution, rng);

        case 1:
            return generate_swap(instance, solution, rng);

        case 2:
            return generate_two_opt(instance, solution, rng);

        case 3:
            return generate_in_out(instance, solution, rng);

        default:
            return {false, Solution{}};
    }
}

// Durante a reparação, somente relocate e swap são utilizados.
// Esses movimentos podem alterar a carga das rotas.
MoveResult generate_repair_neighbor(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng
) {
    if (random_int(rng, 0, 1) == 0) {
        return generate_relocate(instance, solution, rng);
    }

    return generate_swap(instance, solution, rng);
}

// Tenta gerar um vizinho válido, repetindo o sorteio algumas vezes.
MoveResult try_generate_neighbor(
    const Instance& instance,
    const Solution& solution,
    std::mt19937_64& rng,
    bool repair_phase
) {
    constexpr int MAX_ATTEMPTS = 100;

    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt) {
        MoveResult result = repair_phase
            ? generate_repair_neighbor(instance, solution, rng)
            : generate_neighbor(instance, solution, rng);

        if (result.valid) {
            return result;
        }
    }

    return {false, Solution{}};
}

// Probabilidade de aceitar uma solução pior.
bool accept_worse_solution(
    double delta,
    double temperature,
    std::mt19937_64& rng
) {
    if (delta <= 0.0) {
        return true;
    }

    double probability = std::exp(-delta / temperature);

    std::uniform_real_distribution<double> distribution(0.0, 1.0);

    return distribution(rng) < probability;
}

} // namespace

/**
 * Etapa de Recozido Simulado.
 *
 * Fase 1 - Reparação:
 * Enquanto houver excesso de capacidade, aceita somente movimentos
 * válidos que reduzam a sobrecarga.
 *
 * Fase 2 - Otimização:
 * Aplica os quatro operadores e utiliza a probabilidade de Boltzmann
 * para decidir se aceita soluções com custo maior.
 *
 * A temperatura é reduzida por T = alpha * T a cada iteração.
 */
Solution sa_stage(
    const Instance& instance,
    const Solution& initial,
    double temperature,
    double alpha,
    double t_min,
    int max_iterations,
    std::mt19937_64& rng,
    SearchDeadline deadline
) {
    if (temperature <= 0.0) {
        throw std::invalid_argument("A temperatura inicial deve ser positiva.");
    }

    if (alpha <= 0.0 || alpha >= 1.0) {
        throw std::invalid_argument("Alpha deve estar entre 0 e 1.");
    }

    if (t_min <= 0.0) {
        throw std::invalid_argument("A temperatura minima deve ser positiva.");
    }

    if (max_iterations < 0) {
        throw std::invalid_argument("O numero de iteracoes nao pode ser negativo.");
    }

    Solution current = initial.copy();

    // ---------------------------------------------------------
    // FASE 1: REPARAÇÃO DA SOLUÇÃO
    // ---------------------------------------------------------

    int repair_iterations = 0;

    while (!is_feasible(instance, current) &&
           repair_iterations < max_iterations && std::chrono::steady_clock::now() < deadline) {

        MoveResult neighbor = try_generate_neighbor(
            instance, current, rng, true
        );

        // Não foi possível encontrar um movimento válido.
        if (!neighbor.valid) {
            break;
        }

        // Os operadores já verificam se o movimento reduz o excesso.
        current = neighbor.solution.copy();

        ++repair_iterations;
    }

    // Não inicia a otimização com uma solução inviável.
    if (!is_feasible(instance, current)) {
        throw std::runtime_error(
            "O SA nao conseguiu encontrar uma solucao viavel "
            "durante a fase de reparacao."
        );
    }

    // A partir daqui, a melhor solução sempre será viável.
    Solution best = current.copy();

    // ---------------------------------------------------------
    // FASE 2: OTIMIZAÇÃO COM RECOZIDO SIMULADO
    // ---------------------------------------------------------

    int iterations = 0;

    while (temperature > t_min && iterations < max_iterations && std::chrono::steady_clock::now() < deadline) {

        MoveResult neighbor = try_generate_neighbor(
            instance, current, rng, false
        );

        if (std::chrono::steady_clock::now() >= deadline) {
            break;
        }

        if (neighbor.valid) {
            Solution candidate = neighbor.solution.copy();

            double delta = candidate.cost - current.cost;

            // Decide se aceita o vizinho.
            if (accept_worse_solution(delta, temperature, rng)) {
                current = candidate.copy();
            }

            // Atualiza a melhor solução encontrada.
            if (current.cost < best.cost) {
                best = current.copy();
            }
        }

        // Resfriamento da temperatura.
        temperature *= alpha;

        ++iterations;
    }

    return best;
}
