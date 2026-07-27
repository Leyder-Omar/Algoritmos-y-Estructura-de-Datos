#include "biblioteca.hpp"
#include <chrono>
#include <random>

using Clock = std::chrono::high_resolution_clock;

int altura(const NodoB* n) {
    if (!n) return 0;         // ✅ Maneja nullptr
    if (n->esHoja) return 0;
    return 1 + altura(n->hijos[0].get());
}

void benchmarkOrden(int t, int n) {
    ArbolBBiblioteca arbol(t);
    std::mt19937 rng(42);
    std::vector<std::string> codigos;
    for (int i = 0; i < n; i++)
        codigos.push_back(std::to_string(100000+i));
    std::shuffle(codigos.begin(), codigos.end(), rng);

    auto t0 = Clock::now();
    for (auto& c : codigos) arbol.insertar(c, {c, "T", "A", true});
    double ms = std::chrono::duration<double,std::milli>(Clock::now()-t0).count();
    std::cout << "t=" << t << "  n=" << n << "  insercion=" << ms << "ms" << "  altura=" << altura(arbol.buscar(codigos[0]) ? nullptr :
    nullptr) << '\n';
// Nota: para medir altura real, exponer raiz.get() desde la clase
}
int main() {
    int n = 1'000'000;
    std::cout << "Comparando ordenes t para n=" << n << " registros:\n";
    for (int t : {2, 10, 50, 100, 500}) benchmarkOrden(t, n);
    return 0;
}
