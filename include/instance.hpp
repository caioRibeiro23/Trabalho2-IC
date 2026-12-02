#ifndef INSTANCE_HPP
#define INSTANCE_HPP

#include <string>
#include <vector>

struct Instance {
    // Informações gerais
    int num_clients = 0;
    int num_families = 0;
    int total_required_visits = 0;
    int num_vehicles = 0;
    int capacity = 0;

    // Informações das famílias
    std::vector<int> family_sizes;
    std::vector<int> required_visits;
    std::vector<int> family_demands;

    // Família de cada cliente
    // Índice 0 reservado ao depósito (-1)
    // Clientes possuem índices de 1 até num_clients
    // Famílias possuem índices de 0 até num_families - 1
    std::vector<int> client_family;

    // Matriz de custos entre depósito e clientes
    // Dimensão: (num_clients + 1) x (num_clients + 1)
    std::vector<std::vector<int>> costs;
};

// Lê uma instância a partir de um arquivo
Instance read_instance(const std::string& filepath);

#endif

