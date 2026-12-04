
#include "instance.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Verifica uma condicao e interrompe o teste caso ela seja falsa.
void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("FALHA: " + message);
    }
}

int main(int argc, char* argv[]) {
    try {
        // O caminho da instancia deve ser informado como argumento.
        if (argc < 2) {
            std::cerr << "Uso: f_cvrp_instance <caminho_da_instancia>\n";
            return 1;
        }

        std::string filepath = argv[1];

        // Realiza a leitura da instancia.
        Instance instance = read_instance(filepath);

        std::cout << "=== TESTE DE LEITURA DA INSTANCIA ===\n\n";

        // 1. Verifica os dados gerais.
        check(instance.num_clients == 33,
              "Quantidade de clientes incorreta.");

        check(instance.num_families == 3,
              "Quantidade de familias incorreta.");

        check(instance.total_required_visits == 10,
              "Quantidade total de visitas incorreta.");

        check(instance.capacity == 1000,
              "Capacidade incorreta.");

        check(instance.num_vehicles == 1,
              "Quantidade de veiculos incorreta.");

        std::cout << "[OK] Dados gerais da instancia.\n";

        // 2. Verifica os dados das familias.
        std::vector<int> expected_sizes = {8, 12, 13};
        std::vector<int> expected_visits = {6, 3, 1};
        std::vector<int> expected_demands = {56, 65, 56};

        check(instance.family_sizes == expected_sizes,
              "Tamanhos das familias incorretos.");

        check(instance.required_visits == expected_visits,
              "Visitas exigidas incorretas.");

        check(instance.family_demands == expected_demands,
              "Demandas das familias incorretas.");

        std::cout << "[OK] Dados das familias.\n";

        // 3. Verifica a associacao dos clientes as familias.
        check(instance.client_family.size() == 34,
              "Vetor client_family possui tamanho incorreto.");

        check(instance.client_family[0] == -1,
              "O deposito deveria possuir familia -1.");

        check(instance.client_family[1] == 0 &&
              instance.client_family[8] == 0,
              "Associacao incorreta na familia 0.");

        check(instance.client_family[9] == 1 &&
              instance.client_family[20] == 1,
              "Associacao incorreta na familia 1.");

        check(instance.client_family[21] == 2 &&
              instance.client_family[33] == 2,
              "Associacao incorreta na familia 2.");

        std::cout << "[OK] Associacao dos clientes as familias.\n";

        // 4. Verifica as dimensoes da matriz de custos.
        int expected_matrix_size = instance.num_clients + 1;

        check(
            static_cast<int>(instance.costs.size()) == expected_matrix_size,
            "Quantidade de linhas da matriz incorreta."
        );

        for (const auto& row : instance.costs) {
            check(
                static_cast<int>(row.size()) == expected_matrix_size,
                "Quantidade de colunas da matriz incorreta."
            );
        }

        std::cout << "[OK] Dimensoes da matriz de custos: "
                  << expected_matrix_size << " x "
                  << expected_matrix_size << ".\n";

        // 5. Exibe alguns valores da matriz para inspecao.
        std::cout << "\n=== AMOSTRA DA MATRIZ DE CUSTOS ===\n";

        std::cout << "Custo deposito -> cliente 1: "
                  << instance.costs[0][1] << "\n";

        std::cout << "Custo cliente 1 -> deposito: "
                  << instance.costs[1][0] << "\n";

        std::cout << "Custo cliente 1 -> cliente 2: "
                  << instance.costs[1][2] << "\n";

        std::cout << "Custo cliente 33 -> cliente 1: "
                  << instance.costs[33][1] << "\n";

        std::cout << "\n====================================\n";
        std::cout << "TODOS OS TESTES PASSARAM!\n";
        std::cout << "====================================\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "\n" << e.what() << "\n";
        return 1;
    }
}
