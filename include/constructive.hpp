#pragma once

#include "instance.hpp"
#include "solution.hpp"

/**
 * Solução inicial gulosa.
 *
 * Abre K rotas vazias e insere, família por família, exatamente v_l clientes.
 * Se nenhuma inserção respeita a capacidade, a última tentativa entra mesmo assim.
 * O excesso é consertado depois, na busca.
 */
Solution build_initial(const Instance& instance);
