#include "search.hpp"

#include <stdexcept>

/**
 * Etapa de Recozido Simulado.
 * A cada iteração sorteia um movimento. Aceita se o custo não piora.
 * Se piora e a solução continua viável, aceita com probabilidade e^(-delta / T).
 * A temperatura cai com T = alfa * T até o mínimo ou o limite de iterações.
 */
Solution sa_stage(const Instance&, const Solution&, double, double, double, int,
                 std::mt19937_64&) {
    throw std::logic_error("sa_stage ainda não está implementada.");
}
