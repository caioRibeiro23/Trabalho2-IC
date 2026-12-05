#pragma once

#include "instance.hpp"
#include "solution.hpp"

#include <random>

/**
 * Solução inicial gulosa.
 *
 * Abre K rotas vazias e insere, família por família, exatamente v_l clientes.
 * Se nenhuma ordem cabe em Q, fica a tentativa com menor excesso.
 * O excesso é consertado depois, na busca.
 *
 * A versão sem gerador usa a semente 42. A busca passa o gerador da execução.
 */
Solution build_initial(const Instance& instance);
Solution build_initial(const Instance& instance, std::mt19937_64& rng);
