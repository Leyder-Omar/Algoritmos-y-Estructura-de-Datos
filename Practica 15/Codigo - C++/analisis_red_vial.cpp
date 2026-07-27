// ── analisis_red_vial.cpp ─────────────────────────────────────────────────
#include "grafo_puno.hpp"
#include <queue>
#include <unordered_set>
#include <chrono>

std::vector<std::vector<int>> componentesConexas(
        const GrafoPuno& g, const std::unordered_set<int>& excluidos = {}) {
    std::vector<std::vector<int>> componentes;
    std::unordered_set<int> visitados = excluidos;
    for (int inicio = 0; inicio < g.numVertices(); inicio++) {
        if (visitados.count(inicio)) continue;
        std::vector<int> comp;
        std::queue<int> cola; cola.push(inicio); visitados.insert(inicio);
        while (!cola.empty()) {
            int u = cola.front(); cola.pop(); comp.push_back(u);
            for (auto& [v, _] : g.vecinos(u))
                if (!visitados.count(v) && !excluidos.count(v)) {
                    visitados.insert(v); cola.push(v);
                }
        }
        componentes.push_back(comp);
    }
    return componentes;
}

int main() {
    GrafoPuno g(14);
    std::vector<std::tuple<int,int,int>> rutas = {
        {0,1,44},{0,2,55},{0,5,80},{1,6,37},{1,7,70},{1,11,90},
        {2,3,50},{2,4,45},{3,4,25},{5,4,60},{7,8,95},{7,10,110},
        {7,11,75},{8,9,40},{11,12,140},{11,13,180}
    };
    for (auto& [u,v,p] : rutas) g.agregarArista(u,v,p);

    std::cout << "V=" << g.numVertices() << " E=" << g.numAristas()
              << " densidad=" << g.densidad() << '\n';

    auto comp = componentesConexas(g);
    std::cout << "Componentes (sin bloqueos): " << comp.size() << '\n';

    auto compLluvia = componentesConexas(g, {12, 13});
    std::cout << "Componentes (Macusani/Sandia bloqueadas): "
              << compLluvia.size() << '\n';
    return 0;
}
