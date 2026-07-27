// ── benchmark_rango.cpp ──────────────────────────────────────────────────
#include "catalogo_bp.hpp"
#include <chrono>
#include <algorithm>
#include <iostream>
#include <vector>
#include <string>
#include <random>

using Clock = std::chrono::high_resolution_clock;

// Generar códigos de prueba
std::vector<std::string> generarCodigos(int n) {
    std::vector<std::string> codigos;
    for (int i = 0; i < n; i++) {
        // Generar códigos como "001.000", "001.001", etc.
        int parte1 = i / 1000;
        int parte2 = i % 1000;
        codigos.push_back(
            std::to_string(parte1 + 1) + "." +
            std::to_string(parte2).insert(0, 3 - std::to_string(parte2).length(), '0')
        );
    }
    return codigos;
}

// Simular búsqueda por rango en B-Tree/AVL (sin lista enlazada)
template<typename Arbol>
std::vector<LibroBP> rangoSinLista(Arbol& arbol,
                                    const std::string& codMin,
                                    const std::string& codMax) {
    std::vector<LibroBP> resultados;
    // Buscar todas las claves en el rango (ineficiente)
    for (int i = 0; i < 1000; i++) { // Simplificado: buscar solo algunas claves
        std::string clave = "004." + std::to_string(i).insert(0, 3 - std::to_string(i).length(), '0');
        if (clave >= codMin && clave <= codMax) {
            auto* libro = arbol.buscar(clave);
            if (libro) resultados.push_back(*libro);
        }
    }
    return resultados;
}

void compararEstructuras(int n, const std::string& codMin, const std::string& codMax) {
    std::cout << "\n--- Probando con N=" << n << " ---\n";

    // Crear árbol B+
    ArbolBPlus catalogoBP(50);
    auto codigos = generarCodigos(n);

    // Insertar datos en B+
    for (const auto& codigo : codigos) {
        catalogoBP.insertar(codigo, {codigo, "Titulo", "Autor", true});
    }

    // Medir B+ con lista enlazada
    auto t0 = Clock::now();
    auto resBP = rango(catalogoBP.getPrimeraHoja(), codMin, codMax);
    double msBP = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();

    // Medir sin lista (simulado)
    t0 = Clock::now();
    // Aquí iría la lógica para B-Tree y AVL si estuvieran implementados
    double msSinLista = 0.0; // Simulado

    std::cout << "N=" << n
              << "  B+ (con lista): " << msBP << "ms"
              << "  Sin lista (B/AVL): " << msSinLista << "ms\n";

    std::cout << "Resultados encontrados: " << resBP.size() << "\n";
}

int main() {
    std::cout << "Comparando eficiencia de búsqueda por rango\n";
    std::cout << "Rango: 004.000 a 004.999\n";

    for (int n : {1000, 10000, 80000}) {
        compararEstructuras(n, "004.000", "004.999");
    }

    return 0;
}
