#include "search.hpp"

#include <stdexcept>

/**
 * Ciclo gulosa, Recozido Simulado, Busca Tabu.
 * A gulosa roda uma vez. Cada etapa entrega sua melhor solução para a próxima.
 * Depois da Tabu, a temperatura sobe de novo e o ciclo recomeça a partir dela.
 * A melhor global é uma cópia à parte e só muda quando aparece um custo menor.
 */
Solution solve(const Instance&, const SearchConfig&, std::mt19937_64&) {
    throw std::logic_error("solve ainda não está implementada.");
}
