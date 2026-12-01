#include "search.hpp"

#include <stdexcept>

/**
 * Etapa de Busca Tabu.
 * A cada iteração avalia os vizinhos dos quatro movimentos e aplica o mais barato
 * que não está proibido, mesmo que piore a rota atual. O movimento inverso fica
 * proibido por um número fixo de iterações. A aspiração só vale se o vizinho
 * for melhor que a melhor solução global.
 */
Solution tabu_stage(const Instance&, const Solution&, int, int, int,
                    const Solution&) {
    throw std::logic_error("tabu_stage ainda não está implementada.");
}
