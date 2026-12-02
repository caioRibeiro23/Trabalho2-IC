
#include "instance.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

Instance read_instance(const std::string& filepath) {
    std::ifstream file(filepath);

    // Verifica se o arquivo foi aberto corretamente
    if (!file.is_open()) {
        throw std::runtime_error(
            "Erro ao abrir o arquivo da instancia: " + filepath
        );
    }

    Instance instance;

    // 1ª linha: |N| L V Q K
    if (!(file >> instance.num_clients
               >> instance.num_families
               >> instance.total_required_visits
               >> instance.capacity
               >> instance.num_vehicles)) {
        throw std::runtime_error(
            "Erro ao ler a primeira linha da instancia."
        );
    }

    // Verifica os valores gerais da instancia
    if (instance.num_clients <= 0 ||
        instance.num_families <= 0 ||
        instance.total_required_visits < 0 ||
        instance.capacity <= 0 ||
        instance.num_vehicles <= 0) {
        throw std::runtime_error(
            "A instancia possui valores invalidos na primeira linha."
        );
    }

    // 2ª linha: quantidade de membros de cada familia (nl)
    instance.family_sizes.resize(instance.num_families);

    for (int i = 0; i < instance.num_families; i++) {
        if (!(file >> instance.family_sizes[i])) {
            throw std::runtime_error(
                "Erro ao ler os tamanhos das familias."
            );
        }

        if (instance.family_sizes[i] < 0) {
            throw std::runtime_error(
                "Uma familia possui quantidade negativa de membros."
            );
        }
    }

    // Verifica se a soma dos membros corresponde ao numero de clientes
    int total_clients = 0;

    for (int size : instance.family_sizes) {
        total_clients += size;
    }

    if (total_clients != instance.num_clients) {
        throw std::runtime_error(
            "A soma dos membros das familias nao corresponde ao numero de clientes."
        );
    }

    // 3ª linha: quantidade de visitas exigidas por familia (vl)
    instance.required_visits.resize(instance.num_families);

    int total_visits = 0;

    for (int i = 0; i < instance.num_families; i++) {
        if (!(file >> instance.required_visits[i])) {
            throw std::runtime_error(
                "Erro ao ler as visitas exigidas das familias."
            );
        }

        if (instance.required_visits[i] < 0 ||
            instance.required_visits[i] > instance.family_sizes[i]) {
            throw std::runtime_error(
                "Quantidade de visitas invalida para uma familia."
            );
        }

        total_visits += instance.required_visits[i];
    }

    // Verifica se a soma das visitas corresponde ao valor V
    if (total_visits != instance.total_required_visits) {
        throw std::runtime_error(
            "A soma das visitas das familias nao corresponde ao valor V."
        );
    }

    // 4ª linha: demanda de cada familia (dl)
    instance.family_demands.resize(instance.num_families);

    for (int i = 0; i < instance.num_families; i++) {
        if (!(file >> instance.family_demands[i])) {
            throw std::runtime_error(
                "Erro ao ler as demandas das familias."
            );
        }

        if (instance.family_demands[i] < 0) {
            throw std::runtime_error(
                "Uma familia possui demanda negativa."
            );
        }
    }

    // Associa cada cliente a sua respectiva familia
    // O indice 0 representa o deposito e recebe -1.
    // Os clientes sao numerados de 1 ate num_clients.
    instance.client_family.resize(instance.num_clients + 1, -1);

    int client_id = 1;

    for (int family = 0; family < instance.num_families; family++) {
        for (int j = 0; j < instance.family_sizes[family]; j++) {
            instance.client_family[client_id] = family;
            client_id++;
        }
    }

    // 5ª linha em diante: matriz de custos (cij)
    // A matriz possui (num_clients + 1) linhas e colunas,
    // considerando o deposito no indice 0.
    int matrix_size = instance.num_clients + 1;

    instance.costs.resize(
        matrix_size,
        std::vector<int>(matrix_size)
    );

    for (int i = 0; i < matrix_size; i++) {
        for (int j = 0; j < matrix_size; j++) {
            if (!(file >> instance.costs[i][j])) {
                throw std::runtime_error(
                    "Erro ao ler a matriz de custos. "
                    "Verifique se ela possui dimensoes corretas."
                );
            }
        }
    }

    return instance;
}

