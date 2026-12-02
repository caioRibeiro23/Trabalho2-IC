
#include "visualization.hpp"

#include <fstream>
#include <stdexcept>
#include <string>

void export_routes_dot(
    const Instance& instance,
    const Solution& solution,
    const std::string& filepath
) {
    std::ofstream file(filepath);

    if (!file.is_open()) {
        throw std::runtime_error(
            "Nao foi possivel criar o arquivo de visualizacao."
        );
    }

    file << "digraph Rotas {\n";

    // Configurações gerais do diagrama.
    file << "    rankdir=LR;\n";
    file << "    graph [fontname=\"Arial\", "
         << "label=\"Visualizacao das Rotas\", labelloc=t];\n";
    file << "    node [shape=circle, style=filled, "
         << "fontname=\"Arial\", fillcolor=white];\n";
    file << "    edge [fontname=\"Arial\", fontsize=10];\n\n";

    // Cada rota terá um agrupamento próprio.
    for (int r = 0; r < static_cast<int>(solution.routes.size()); ++r) {

        const auto& route = solution.routes[r];

        file << "    subgraph cluster_" << r << " {\n";

        file << "        label=\"Veiculo " << r + 1
             << " | Carga: " << solution.loads[r]
             << "/" << instance.capacity
             << " | Custo: "
             << route_cost(instance, route) << "\";\n";

        file << "        style=rounded;\n";
        file << "        color=gray;\n\n";

        // Depósito exclusivo para esta representação da rota.
        std::string depot = "depot_" + std::to_string(r);

        file << "        " << depot
             << " [label=\"Deposito\", shape=doublecircle, "
             << "fillcolor=lightyellow];\n";

        // Cria os nós dos clientes.
        for (int client : route) {

            int family = instance.client_family[client];

            std::string node = "r" + std::to_string(r)
                             + "_c" + std::to_string(client);

            file << "        " << node
                 << " [label=\"Cliente " << client
                 << "\\nFamilia " << family
                 << "\\nDemanda "
                 << instance.family_demands[family]
                 << "\"];\n";
        }

        file << "\n";

        // Conecta depósito -> clientes -> depósito.
        int previous = 0;
        std::string previous_node = depot;

        for (int client : route) {

            std::string current_node = "r" + std::to_string(r)
                                     + "_c" + std::to_string(client);

            int edge_cost = instance.costs[previous][client];

            file << "        " << previous_node
                 << " -> " << current_node
                 << " [label=\"" << edge_cost << "\"];\n";

            previous = client;
            previous_node = current_node;
        }

        // Retorno ao depósito.
        int return_cost = previous == 0
            ? 0
            : instance.costs[previous][0];

        if (!route.empty()) {
            file << "        " << previous_node
                 << " -> " << depot
                 << " [label=\"" << return_cost << "\"];\n";
        }

        file << "    }\n\n";
    }

    // Exibe os clientes que não foram selecionados.
    if (!solution.unvisited.empty()) {

        file << "    subgraph cluster_unvisited {\n";
        file << "        label=\"Clientes nao visitados\";\n";
        file << "        style=dashed;\n";
        file << "        color=gray;\n";

        for (int client : solution.unvisited) {

            int family = instance.client_family[client];

            file << "        unvisited_" << client
                 << " [label=\"Cliente " << client
                 << "\\nFamilia " << family
                 << "\", style=filled, fillcolor=lightgray];\n";
        }

        file << "    }\n";
    }

    file << "}\n";

    file.close();
}
