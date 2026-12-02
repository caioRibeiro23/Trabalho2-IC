#include "operators.hpp"

#include <algorithm>

namespace {

MoveResult rejected() {
    return MoveResult{false, Solution{}};
}

int demand_of(const Instance& instance, int customer) {
    if (customer < 0 || customer >= static_cast<int>(instance.client_family.size())) {
        return 0;
    }

    int family = instance.client_family[customer];
    if (family < 0 || family >= static_cast<int>(instance.family_demands.size())) {
        return 0;
    }

    return instance.family_demands[family];
}

int load_of(const Instance& instance, const std::vector<int>& route) {
    int load = 0;
    for (int customer : route) {
        load += demand_of(instance, customer);
    }
    return load;
}

bool route_ok(const Solution& solution, int route) {
    return route >= 0 && route < static_cast<int>(solution.routes.size());
}

int index_of(const std::vector<int>& route, int customer) {
    for (int i = 0; i < static_cast<int>(route.size()); ++i) {
        if (route[i] == customer) {
            return i;
        }
    }
    return -1;
}

// Quanto a rota passou de Q. Se cabe, o excesso é zero.
int excess_of(int load, int capacity) {
    if (load > capacity) {
        return load - capacity;
    }
    return 0;
}

// Soma o excesso de todas as rotas. É esse número que a busca tem que derrubar.
int total_excess(const Instance& instance, const Solution& solution) {
    int excess = 0;
    for (const std::vector<int>& route : solution.routes) {
        excess += excess_of(load_of(instance, route), instance.capacity);
    }
    return excess;
}

// A gulosa é o único lugar que pode nascer acima de Q.
// Enquanto sobrar excesso, o movimento só entra se ele diminuir.
// Quando toda rota já cabe, não deixa estourar de novo.
// 2-opt e In-Out não mudam carga, então durante o conserto eles são recusados.
bool capacity_ok(const Instance& instance, const Solution& current, const Solution& next) {
    int old_excess = total_excess(instance, current);
    int new_excess = total_excess(instance, next);

    if (old_excess == 0) {
        return new_excess == 0;
    }
    return new_excess < old_excess;
}

void refresh(const Instance& instance, Solution& solution) {
    solution.loads.resize(solution.routes.size());
    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {
        solution.loads[r] = load_of(instance, solution.routes[r]);
    }
    solution.cost = total_cost(instance, solution.routes);
}

}  // namespace

MoveResult relocate(const Instance& instance, const Solution& solution,
                    int customer, int route_from, int route_to, int position) {
    if (!route_ok(solution, route_from) || !route_ok(solution, route_to)) {
        return rejected();
    }

    int from_index = index_of(solution.routes[route_from], customer);
    if (from_index < 0) {
        return rejected();
    }

    bool same_route = route_from == route_to;
    // Levar o único cliente para outra rota deixaria a origem vazia.
    if (!same_route && solution.routes[route_from].size() == 1) {
        return rejected();
    }

    Solution next = solution.copy();
    next.routes[route_from].erase(next.routes[route_from].begin() + from_index);

    // position é o índice depois da remoção. 0 coloca no começo.
    if (position < 0 || position > static_cast<int>(next.routes[route_to].size())) {
        return rejected();
    }
    // Mesma rota e mesma posição: a solução não muda.
    if (same_route && position == from_index) {
        return rejected();
    }

    next.routes[route_to].insert(next.routes[route_to].begin() + position, customer);

    if (!capacity_ok(instance, solution, next)) {
        return rejected();
    }

    refresh(instance, next);
    return MoveResult{true, next};
}

MoveResult swap(const Instance& instance, const Solution& solution,
                int customer_a, int customer_b) {
    if (customer_a == customer_b) {
        return rejected();
    }

    int route_a = -1;
    int index_a = -1;
    int route_b = -1;
    int index_b = -1;

    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {
        int found_a = index_of(solution.routes[r], customer_a);
        int found_b = index_of(solution.routes[r], customer_b);
        if (found_a >= 0) {
            route_a = r;
            index_a = found_a;
        }
        if (found_b >= 0) {
            route_b = r;
            index_b = found_b;
        }
    }

    if (route_a < 0 || route_b < 0) {
        return rejected();
    }

    Solution next = solution.copy();
    std::swap(next.routes[route_a][index_a], next.routes[route_b][index_b]);

    // Na mesma rota a carga não muda. Entre rotas, muda se as demandas forem diferentes.
    if (!capacity_ok(instance, solution, next)) {
        return rejected();
    }

    refresh(instance, next);
    return MoveResult{true, next};
}

MoveResult two_opt(const Instance& instance, const Solution& solution,
                   int route, int i, int j) {
    if (!route_ok(solution, route)) {
        return rejected();
    }

    const std::vector<int>& current = solution.routes[route];
    if (i < 0 || j >= static_cast<int>(current.size()) || i >= j) {
        return rejected();
    }

    Solution next = solution.copy();
    // i e j entram no trecho. Inverter não troca quem está na rota, só a ordem.
    std::reverse(next.routes[route].begin() + i, next.routes[route].begin() + j + 1);

    if (!capacity_ok(instance, solution, next)) {
        return rejected();
    }

    refresh(instance, next);
    return MoveResult{true, next};
}

MoveResult in_out(const Instance& instance, const Solution& solution,
                  int leaving, int entering, int route, int position) {
    if (!route_ok(solution, route) || leaving == entering) {
        return rejected();
    }
    if (leaving < 1 || entering < 1 ||
        leaving > instance.num_clients || entering > instance.num_clients) {
        return rejected();
    }
    // Só membro da mesma família. Assim v_l continua igual e a demanda também.
    if (instance.client_family[leaving] != instance.client_family[entering]) {
        return rejected();
    }

    int leave_index = index_of(solution.routes[route], leaving);
    if (leave_index < 0) {
        return rejected();
    }
    if (std::find(solution.unvisited.begin(), solution.unvisited.end(), entering) ==
        solution.unvisited.end()) {
        return rejected();
    }

    Solution next = solution.copy();
    next.routes[route].erase(next.routes[route].begin() + leave_index);

    if (position < 0 || position > static_cast<int>(next.routes[route].size())) {
        return rejected();
    }

    next.routes[route].insert(next.routes[route].begin() + position, entering);

    // Quem entrou sai da lista de fora. Quem saiu vai para lá.
    auto it = std::find(next.unvisited.begin(), next.unvisited.end(), entering);
    next.unvisited.erase(it);
    next.unvisited.push_back(leaving);

    if (!capacity_ok(instance, solution, next)) {
        return rejected();
    }

    refresh(instance, next);
    return MoveResult{true, next};
}