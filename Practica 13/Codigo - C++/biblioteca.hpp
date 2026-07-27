
#pragma once
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <iostream>

struct Libro {
    std::string codigoTopo, titulo, autor;
    bool disponible = true;
};

struct NodoB {
    std::vector<std::string>                claves;
    std::vector<Libro>                       libros;
    std::vector<std::unique_ptr<NodoB>>      hijos;
    bool                                       esHoja = true;
};

class ArbolBBiblioteca {
    int t;
    std::unique_ptr<NodoB> raiz;

    void split(NodoB* padre, int i, NodoB* y) {
        auto z = std::make_unique<NodoB>();
        z->esHoja = y->esHoja;
        z->claves.assign(y->claves.begin()+t, y->claves.end());
        z->libros.assign(y->libros.begin()+t, y->libros.end());
        if (!y->esHoja)
            for (size_t k=t; k<y->hijos.size(); k++)
                z->hijos.push_back(std::move(y->hijos[k]));
        std::string claveMedia = y->claves[t-1];
        Libro libroMedio        = y->libros[t-1];
        y->claves.resize(t-1); y->libros.resize(t-1);
        if (!y->esHoja) y->hijos.resize(t);
        padre->hijos.insert(padre->hijos.begin()+i+1, std::move(z));
        padre->claves.insert(padre->claves.begin()+i, claveMedia);
        padre->libros.insert(padre->libros.begin()+i, libroMedio);
    }

    void insertarNoLleno(NodoB* nodo, const std::string& codigo, Libro lib) {
        int i = (int)nodo->claves.size()-1;
        if (nodo->esHoja) {
            nodo->claves.push_back(""); nodo->libros.push_back(Libro{});
            while (i>=0 && codigo < nodo->claves[i]) {
                nodo->claves[i+1]=nodo->claves[i]; nodo->libros[i+1]=nodo->libros[i]; i--;
            }
            nodo->claves[i+1]=codigo; nodo->libros[i+1]=std::move(lib);
        } else {
            while (i>=0 && codigo < nodo->claves[i]) i--;
            i++;
            if ((int)nodo->hijos[i]->claves.size()==2*t-1) {
                split(nodo, i, nodo->hijos[i].get());
                if (codigo > nodo->claves[i]) i++;
            }
            insertarNoLleno(nodo->hijos[i].get(), codigo, std::move(lib));
        }
    }

public:
    explicit ArbolBBiblioteca(int orden=50) : t(orden), raiz(std::make_unique<NodoB>()) {}

    void insertar(const std::string& codigo, Libro lib) {
        if ((int)raiz->claves.size() == 2*t-1) {
            auto s = std::make_unique<NodoB>();
            s->esHoja = false;
            s->hijos.push_back(std::move(raiz));
            split(s.get(), 0, s->hijos[0].get());
            raiz = std::move(s);
        }
        insertarNoLleno(raiz.get(), codigo, std::move(lib));
    }

    const Libro* buscar(const std::string& codigo) const {
        return buscarRec(raiz.get(), codigo);
    }
    const Libro* buscarRec(const NodoB* n, const std::string& codigo) const {
        int i = 0;
        while (i < (int)n->claves.size() && codigo > n->claves[i]) i++;
        if (i < (int)n->claves.size() && n->claves[i] == codigo) return &n->libros[i];
        if (n->esHoja) return nullptr;
        return buscarRec(n->hijos[i].get(), codigo);
    }
};
