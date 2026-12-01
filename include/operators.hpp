#pragma once

#include "instance.hpp"
#include "solution.hpp"


struct MoveResult {
    bool valid;
    Solution solution;
};

/**
 * Os quatro movimentos. Cada um devolve o vizinho com valid=true, ou valid=false
 * se o movimento for inválido.
 * Relocate move um cliente. Swap troca dois. 2-opt inverte um trecho da mesma rota.
 * In-Out troca um visitado por outro da mesma família que estava de fora.
 * Nenhum movimento pode esvaziar uma rota nem criar uma rota nova.
 */
MoveResult relocate(const Instance&, const Solution&, int customer,
                    int route_from, int route_to, int position);
MoveResult swap(const Instance&, const Solution&, int customer_a, int customer_b);
MoveResult two_opt(const Instance&, const Solution&, int route, int i, int j);
MoveResult in_out(const Instance&, const Solution&, int leaving, int entering,
                  int route, int position);
