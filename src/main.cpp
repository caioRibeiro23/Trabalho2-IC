#include "instance.hpp"
#include "search.hpp"

#include <iostream>

/** Roda o método em uma instância. */
int main(int argc, char*[]) {
    if (argc != 2) {
        std::cerr << "Uso: f_cvrp_main <caminho-da-instancia>\n";
        return 1;
    }
    std::cerr << "O método ainda não está implementado.\n";
    return 1;
}
