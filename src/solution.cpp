#include "solution.hpp"

#include <stdexcept>

Solution Solution::copy() const {
    throw std::logic_error("Solution::copy ainda não está implementada.");
}

double route_cost(const Instance& /*instance*/, const std::vector<int>& /*route*/) {
    throw std::logic_error("route_cost ainda não está implementada.");
}

double total_cost(const Instance& /*instance*/,
                  const std::vector<std::vector<int>>& /*routes*/) {
    throw std::logic_error("total_cost ainda não está implementada.");
}
