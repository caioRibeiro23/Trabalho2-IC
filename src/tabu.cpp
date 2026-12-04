
#include "search.hpp"
#include "operators.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>
#include <chrono>

bool deadline_reached(const SearchDeadline& deadline) {
    return std::chrono::steady_clock::now() >= deadline;
}

namespace {
    enum MoveType {
        RELOCATE,
        SWAP,
        TWO_OPT,
        IN_OUT
    };

    struct TabuMove {
        MoveType type;

        int customer_a;
        int customer_b;

        int route_from;
        int route_to;

        int position;

        int expiration_iteration;
    };

    // inverse_move guarda o movimento que será proibido após sua execução.
    struct Candidate {
        Solution solution;
        TabuMove inverse_move;
    };

    // A expiração não faz parte da comparação.
    bool same_move(const TabuMove& a, const TabuMove& b) {
        return a.type == b.type &&
            a.customer_a == b.customer_a &&
            a.customer_b == b.customer_b &&
            a.route_from == b.route_from &&
            a.route_to == b.route_to &&
            a.position == b.position;
    }

    // Calcula a carga de uma rota.
    int route_load(const Instance& instance,
                const std::vector<int>& route) {

        int load = 0;

        for (int customer : route) {
            int family = instance.client_family[customer];
            load += instance.family_demands[family];
        }

        return load;
    }

    // Verifica se todas as rotas respeitam a capacidade.
    bool is_feasible(const Instance& instance,
                    const Solution& solution) {

        for (const auto& route : solution.routes) {
            if (route_load(instance, route) > instance.capacity) {
                return false;
            }
        }

        return true;
    }

    // Remove movimentos cujo período tabu já terminou e verifica se o movimento consultado está proibido.
    bool is_tabu(std::vector<TabuMove>& tabu_list,
                const TabuMove& move,
                int iteration) {

        tabu_list.erase(
            std::remove_if(
                tabu_list.begin(),
                tabu_list.end(),
                [iteration](const TabuMove& tabu) {
                    return tabu.expiration_iteration < iteration;
                }
            ),
            tabu_list.end()
        );

        for (const TabuMove& tabu : tabu_list) {
            if (same_move(tabu, move)) {
                return true;
            }
        }

        return false;
    }

    void add_tabu(std::vector<TabuMove>& tabu_list,
                TabuMove move,
                int iteration,
                int tenure) {

        move.expiration_iteration = iteration + tenure;

        // Evita registros duplicados.
        tabu_list.erase(
            std::remove_if(
                tabu_list.begin(),
                tabu_list.end(),
                [&move](const TabuMove& tabu) {
                    return same_move(tabu, move);
                }
            ),
            tabu_list.end()
        );

        tabu_list.push_back(move);
    }

    // Considera um candidato e verifica se ele pode ser escolhido.
    void consider_candidate(
        const Solution& candidate_solution,
        const TabuMove& forward_move,
        const TabuMove& inverse_move,
        const Solution& global_best,
        std::vector<TabuMove>& tabu_list,
        int iteration,
        bool& found,
        Candidate& best_candidate
    ) {
        // Verifica se o movimento está proibido.
        bool forbidden = is_tabu(
            tabu_list,
            forward_move,
            iteration
        );

        // Aspiração: permite um movimento tabu se ele produzir uma solução melhor que a melhor global.
        if (forbidden &&
            candidate_solution.cost >= global_best.cost) {
            return;
        }

        // Mantém somente o vizinho de menor custo.
        if (!found || candidate_solution.cost < best_candidate.solution.cost) {

            best_candidate.solution = candidate_solution;
            best_candidate.inverse_move = inverse_move;

            found = true;
        }
    }

    // Gera e avalia todos os vizinhos Relocate.
    void generate_relocate_candidates(
        const Instance& instance,
        const Solution& current,
        const Solution& global_best,
        std::vector<TabuMove>& tabu_list,
        int iteration,
        bool& found,
        Candidate& best_candidate,
        SearchDeadline deadline
    ) {

        for (int from = 0; from < static_cast<int>(current.routes.size()); ++from) {

            const auto& source = current.routes[from];

            for (int i = 0; i < static_cast<int>(source.size()); ++i) {

                int customer = source[i];

                for (int to = 0; to < static_cast<int>(current.routes.size()); ++to) {

                    int destination_size =
                        static_cast<int>(current.routes[to].size());

                    if (from == to) {
                        --destination_size;
                    }

                    // A posição é calculada depois da remoção.
                    for (int position = 0;
                        position <= destination_size;
                        ++position) {

                        if (deadline_reached(deadline)) {
                            return;
                        }

                        MoveResult result = relocate(
                            instance, current,
                            customer, from, to, position
                        );

                        if (!result.valid) {
                            continue;
                        }

                        TabuMove forward{
                            RELOCATE,
                            customer, -1,
                            from, to,
                            position, 0
                        };

                        // Movimento inverso: devolver o cliente
                        // à rota e posição anteriores.
                        TabuMove inverse{
                            RELOCATE,
                            customer, -1,
                            to, from,
                            i, 0
                        };

                        consider_candidate(
                            result.solution,
                            forward,
                            inverse,
                            global_best,
                            tabu_list,
                            iteration,
                            found,
                            best_candidate
                        );
                    }
                }
            }
        }
    }

    // Gera e avalia todos os vizinhos Swap.
    void generate_swap_candidates(
        const Instance& instance,
        const Solution& current,
        const Solution& global_best,
        std::vector<TabuMove>& tabu_list,
        int iteration,
        bool& found,
        SearchDeadline deadline,
        Candidate& best_candidate
    ) {

        std::vector<int> customers;

        for (const auto& route : current.routes) {
            for (int customer : route) {
                customers.push_back(customer);
            }
        }

        for (int i = 0; i < static_cast<int>(customers.size()); ++i) {

            for (int j = i + 1; j < static_cast<int>(customers.size()); ++j) {

                if (deadline_reached(deadline)) {
                    return;
                }
                
                int a = customers[i];
                int b = customers[j];

                MoveResult result = swap(
                    instance, current, a, b
                );

                if (!result.valid) {
                    continue;
                }

                TabuMove forward{
                    SWAP,
                    a, b,
                    -1, -1,
                    -1, 0
                };

                // Swap é simétrico: seu inverso é o próprio movimento.
                TabuMove inverse = forward;

                consider_candidate(
                    result.solution,
                    forward,
                    inverse,
                    global_best,
                    tabu_list,
                    iteration,
                    found,
                    best_candidate
                );
            }
        }
    }

    // Gera e avalia todos os vizinhos 2-opt.
    void generate_two_opt_candidates(
        const Instance& instance,
        const Solution& current,
        const Solution& global_best,
        std::vector<TabuMove>& tabu_list,
        int iteration,
        bool& found,
        Candidate& best_candidate,
        SearchDeadline deadline
    ) {

        for (int r = 0; r < static_cast<int>(current.routes.size()); ++r) {

            int size = static_cast<int>(current.routes[r].size());

            for (int i = 0; i < size; ++i) {

                for (int j = i + 1; j < size; ++j) {

                    if (deadline_reached(deadline)) {
                        return;
                    }

                    MoveResult result = two_opt(
                        instance, current, r, i, j
                    );

                    if (!result.valid) {
                        continue;
                    }

                    TabuMove forward{
                        TWO_OPT,
                        -1, -1,
                        r, r,
                        static_cast<int>(
                            i * (current.routes[r].size() + 1) + j
                        )
                    };

                    // Inverter o mesmo segmento novamente desfaz o 2-opt.
                    TabuMove inverse = forward;

                    consider_candidate(
                        result.solution,
                        forward,
                        inverse,
                        global_best,
                        tabu_list,
                        iteration,
                        found,
                        best_candidate
                    );
                }
            }
        }
    }

    // Gera e avalia todos os vizinhos In-Out.
    void generate_in_out_candidates(
        const Instance& instance,
        const Solution& current,
        const Solution& global_best,
        std::vector<TabuMove>& tabu_list,
        int iteration,
        bool& found,
        SearchDeadline deadline,
        Candidate& best_candidate
    ) {

        for (int r = 0; r < static_cast<int>(current.routes.size()); ++r) {

            const auto& route = current.routes[r];

            for (int leaving : route) {

                for (int entering : current.unvisited) {

                    int size_after_removal =
                        static_cast<int>(route.size()) - 1;

                    for (int position = 0;
                        position <= size_after_removal;
                        ++position) {

                        if (deadline_reached(deadline)) {
                            return;
                        }

                        MoveResult result = in_out(
                            instance,
                            current,
                            leaving,
                            entering,
                            r,
                            position
                        );

                        if (!result.valid) {
                            continue;
                        }

                        TabuMove forward{
                            IN_OUT,
                            leaving, entering,
                            r, r,
                            position, 0
                        };

                        // Inverso: retirar quem entrou e
                        // inserir novamente quem saiu.
                        TabuMove inverse{
                            IN_OUT,
                            entering, leaving,
                            r, r,
                            position, 0
                        };

                        consider_candidate(
                            result.solution,
                            forward,
                            inverse,
                            global_best,
                            tabu_list,
                            iteration,
                            found,
                            best_candidate
                        );
                    }
                }
            }
        }
    }
}

// ============================================================
// BUSCA TABU
// ============================================================

Solution tabu_stage(
    const Instance& instance,
    const Solution& initial,
    int tenure,
    int max_iterations,
    int stagnant_limit,
    const Solution& global_best,
    SearchDeadline deadline
) {

    // --------------------------------------------------------
    // 1. Validação dos parâmetros e da solução inicial
    // --------------------------------------------------------

    if (tenure <= 0) {
        throw std::invalid_argument("Tabu tenure deve ser positivo.");
    }

    if (max_iterations <= 0) {
        throw std::invalid_argument("Max iterations deve ser positivo.");
    }

    if (stagnant_limit <= 0) {
        throw std::invalid_argument("Stagnant limit deve ser positivo.");
    }

    if (!is_feasible(instance, initial)) {
        throw std::invalid_argument(
            "Busca Tabu exige uma solução inicial viável."
        );
    }

    // --------------------------------------------------------
    // 2. Inicialização
    // --------------------------------------------------------

    Solution current = initial;
    Solution best = initial;

    std::vector<TabuMove> tabu_list;

    int stagnant_iterations = 0;

    // --------------------------------------------------------
    // 3. Iterações da Busca Tabu
    // --------------------------------------------------------

    for (int iteration = 1; iteration <= max_iterations;++iteration) {

        if (deadline_reached(deadline)) {
            break;
        }

        bool found = false;

        Candidate best_candidate;

        // ----------------------------------------------------
        // 3.1 Gerar e avaliar vizinhos dos quatro operadores
        // ----------------------------------------------------

        generate_relocate_candidates(
            instance, current, global_best,
            tabu_list, iteration,
            found, best_candidate, deadline
        );

        if (deadline_reached(deadline)) {
            return best;
        }

        generate_swap_candidates(
            instance, current, global_best,
            tabu_list, iteration,
            found,deadline, best_candidate
        );

        if (deadline_reached(deadline)) {
            return best;
        }

        generate_two_opt_candidates(
            instance, current, global_best,
            tabu_list, iteration,
            found, best_candidate, deadline
        );

        if (deadline_reached(deadline)) {
            return best;
        }

        generate_in_out_candidates(
            instance, current, global_best,
            tabu_list, iteration,
            found,deadline, best_candidate
        );

        if (deadline_reached(deadline)) {
            return best;
        }

        // ----------------------------------------------------
        // 3.2 Verificar se existe algum vizinho permitido
        // ----------------------------------------------------

        if (!found) {
            break;
        }

        // ----------------------------------------------------
        // 3.3 Atualizar a solução atual e registrar o movimento inverso como tabu
        // ----------------------------------------------------

        current = best_candidate.solution;

        add_tabu(
            tabu_list,
            best_candidate.inverse_move,
            iteration,
            tenure
        );

        // ----------------------------------------------------
        // 3.4 Atualizar a melhor solução encontrada
        // ----------------------------------------------------

        if (current.cost < best.cost) {
            best = current;
            stagnant_iterations = 0;
        } else {
            ++stagnant_iterations;
        }

        // ----------------------------------------------------
        // 3.5 Critério de parada por estagnação
        // ----------------------------------------------------

        if (stagnant_iterations >= stagnant_limit) {
            break;
        }
    }
    return best;
}
