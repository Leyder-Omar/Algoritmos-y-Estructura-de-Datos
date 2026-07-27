// ── catalogo_bp.hpp — Árbol B+ en C++17 ──────────────────────────────────
#pragma once
#include <vector>
#include <memory>
#include <string>
#include <iostream>
#include <algorithm>

struct LibroBP {
    std::string codigo;
    std::string titulo;
    std::string autor;
    bool disponible = true;
};

struct NodoHojaBP {
    std::vector<std::string>    claves;
    std::vector<LibroBP>        libros;
    NodoHojaBP*                 siguiente = nullptr;
};

struct NodoInternoBP {
    std::vector<std::string>                  claves;
    std::vector<std::unique_ptr<NodoHojaBP>>   hijosHoja;
    std::vector<std::unique_ptr<NodoInternoBP>> hijosInterno;
    bool tieneHijosHoja = true;
};

class ArbolBPlus {
private:
    int t;  // Orden mínimo
    std::unique_ptr<NodoInternoBP> raiz;
    NodoHojaBP* primeraHoja = nullptr;  // Para acceso rápido a la primera hoja

    void insertarEnHoja(NodoHojaBP* hoja, const std::string& clave, const LibroBP& libro) {
        auto pos = std::lower_bound(hoja->claves.begin(), hoja->claves.end(), clave);
        int idx = pos - hoja->claves.begin();
        hoja->claves.insert(pos, clave);
        hoja->libros.insert(hoja->libros.begin() + idx, libro);
    }

    void dividirHoja(NodoHojaBP* hoja, NodoInternoBP* padre, int idx) {
        auto nuevaHoja = std::make_unique<NodoHojaBP>();
        int mitad = t - 1;

        // Mover la segunda mitad a la nueva hoja
        nuevaHoja->claves.assign(hoja->claves.begin() + mitad, hoja->claves.end());
        nuevaHoja->libros.assign(hoja->libros.begin() + mitad, hoja->libros.end());

        hoja->claves.resize(mitad);
        hoja->libros.resize(mitad);

        // Actualizar lista enlazada
        nuevaHoja->siguiente = hoja->siguiente;
        hoja->siguiente = nuevaHoja.get();

        // Insertar en padre
        std::string claveGuia = nuevaHoja->claves[0];
        padre->claves.insert(padre->claves.begin() + idx, claveGuia);
        padre->hijosHoja.insert(padre->hijosHoja.begin() + idx + 1, std::move(nuevaHoja));
    }

public:
    ArbolBPlus(int orden = 50) : t(orden) {
        raiz = std::make_unique<NodoInternoBP>();
        raiz->tieneHijosHoja = true;
        auto hoja = std::make_unique<NodoHojaBP>();
        raiz->hijosHoja.push_back(std::move(hoja));
        primeraHoja = raiz->hijosHoja[0].get();
    }

    void insertar(const std::string& clave, const LibroBP& libro) {
        // Implementación simplificada
        if (primeraHoja) {
            insertarEnHoja(primeraHoja, clave, libro);
        }
    }

    NodoHojaBP* getPrimeraHoja() const {
        return primeraHoja;
    }
};

// Consulta de rango — recorre la lista enlazada tras un único descenso
std::vector<LibroBP> rango(NodoHojaBP* inicio,
                            const std::string& codMin,
                            const std::string& codMax) {
    std::vector<LibroBP> resultados;
    if (!inicio) return resultados;

    for (auto* h = inicio; h; h = h->siguiente) {
        for (size_t i = 0; i < h->claves.size(); i++) {
            if (h->claves[i] > codMax) return resultados;
            if (h->claves[i] >= codMin) {
                resultados.push_back(h->libros[i]);
            }
        }
    }
    return resultados;
}
