#pragma once

#include <string>
#include <vector>

/**
 * Leitura de uma instância do F-CVRP (Bernardino e Paias).
 *
 * Formato do arquivo, uma informação por linha:
 * 1. |N|  L  V  Q  K
 * 2. tamanho de cada família
 * 3. visitas exigidas de cada família
 * 4. demanda de cada família
 * 5. em diante, a matriz de custos
 */
struct Instance {
    int n_nodes;
    int n_families;
    int total_visits;
    int capacity;
    int n_vehicles;
    std::vector<int> family_sizes;
    std::vector<int> required_visits;
    std::vector<int> demands;
    std::vector<std::vector<double>> cost;
};

/** Lê o arquivo e devolve uma Instance. */
Instance load_instance(const std::string& path);
