#include "solution.hpp"

Solution Solution::copy() const {
    return *this;
}

double route_cost(const Instance& instance, const std::vector<int>& route) {
    if (route.empty()) {
        return 0.0;
    }

    double cost = instance.costs[0][route.front()];

    for (std::size_t i = 0; i + 1 < route.size(); ++i) {
        cost += instance.costs[route[i]][route[i + 1]];
    }

    cost += instance.costs[route.back()][0];
    return cost;
}

double total_cost(const Instance& instance,
                  const std::vector<std::vector<int>>& routes) {
    double cost = 0.0;

    for (const std::vector<int>& route : routes) {
        cost += route_cost(instance, route);
    }

    return cost;
}