#ifndef VALIDATION_HPP
#define VALIDATION_HPP

#include "instance.hpp"
#include "solution.hpp"

/**
 * Valida a estrutura e as restrições de uma solução F-CVRP.
 *
 * Lança std::runtime_error caso encontre alguma inconsistência.
 */
void validate_solution(
    const Instance& instance,
    const Solution& solution
);

#endif