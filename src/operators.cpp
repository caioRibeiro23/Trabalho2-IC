#include "operators.hpp"

#include <stdexcept>

MoveResult relocate(const Instance&, const Solution&, int, int, int, int) {
    throw std::logic_error("relocate ainda não está implementada.");
}

MoveResult swap(const Instance&, const Solution&, int, int) {
    throw std::logic_error("swap ainda não está implementada.");
}

MoveResult two_opt(const Instance&, const Solution&, int, int, int) {
    throw std::logic_error("two_opt ainda não está implementada.");
}

MoveResult in_out(const Instance&, const Solution&, int, int, int, int) {
    throw std::logic_error("in_out ainda não está implementada.");
}
