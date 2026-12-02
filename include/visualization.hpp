
#pragma once

#include "instance.hpp"
#include "solution.hpp"

#include <string>

// Exporta a solução para um arquivo Graphviz (.dot).
void export_routes_dot(
    const Instance& instance,
    const Solution& solution,
    const std::string& filepath
);
