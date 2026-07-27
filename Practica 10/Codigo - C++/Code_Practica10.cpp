// ── Actividad 5: Framework de verificación en C++17 ─────────────────────
#include <cassert>
#include <random>
#include <climits>
#include <cmath>
#include <iostream>
#include <vector>
#include <algorithm>
#include <memory>
#include <string>

// ── Definiciones necesarias ──────────────────────────────────────────────
enum EstadoAcademico { ACTIVO, INACTIVO, EGRESADO };

struct Estudiante {
    int codigo;
    std::string nombre;
    std::string apellido;
    float promedio;
    int creditos;
    EstadoAcademico estado;
    std::string periodo;

    // Constructor para facilitar la creación
    Estudiante(int c = 0, const std::string& n = "", const std::string& a = "",
               float p = 0.0f, int cr = 0, EstadoAcademico e = ACTIVO,
               const std::string& per = "")
        : codigo(c), nombre(n), apellido(a), promedio(p), creditos(cr),
          estado(e), periodo(per) {}
};

struct NodoBST {
    Estudiante dato;
    std::unique_ptr<NodoBST> izquierdo;
    std::unique_ptr<NodoBST> derecho;

    NodoBST(const Estudiante& est) : dato(est), izquierdo(nullptr), derecho(nullptr) {}
};

// ── Clase ArbolAcademico ──────────────────────────────────────────────────
class ArbolAcademico {
private:
    std::unique_ptr<NodoBST> raiz;

    void insertarRec(std::unique_ptr<NodoBST>& nodo, const Estudiante& est) {
        if (!nodo) {
            nodo = std::make_unique<NodoBST>(est);
            return;
        }
        if (est.codigo < nodo->dato.codigo)
            insertarRec(nodo->izquierdo, est);
        else if (est.codigo > nodo->dato.codigo)
            insertarRec(nodo->derecho, est);
        // Si es igual, no hacer nada (no duplicados)
    }

    bool eliminarRec(std::unique_ptr<NodoBST>& nodo, int codigo) {
        if (!nodo) return false;

        if (codigo < nodo->dato.codigo)
            return eliminarRec(nodo->izquierdo, codigo);
        if (codigo > nodo->dato.codigo)
            return eliminarRec(nodo->derecho, codigo);

        // Nodo encontrado
        if (!nodo->izquierdo) {
            nodo = std::move(nodo->derecho);
        } else if (!nodo->derecho) {
            nodo = std::move(nodo->izquierdo);
        } else {
            // Encontrar sucesor in-order (mínimo del subárbol derecho)
            NodoBST* sucesor = nodo->derecho.get();
            NodoBST* padreSucesor = nodo.get();
            while (sucesor->izquierdo) {
                padreSucesor = sucesor;
                sucesor = sucesor->izquierdo.get();
            }

            nodo->dato = sucesor->dato;

            // Eliminar el sucesor
            if (padreSucesor->izquierdo.get() == sucesor)
                padreSucesor->izquierdo = std::move(sucesor->derecho);
            else
                padreSucesor->derecho = std::move(sucesor->derecho);
        }
        return true;
    }

    void inOrderRec(const NodoBST* n, std::vector<Estudiante>& v) const {
        if (!n) return;
        inOrderRec(n->izquierdo.get(), v);
        v.push_back(n->dato);
        inOrderRec(n->derecho.get(), v);
    }

    int alturaRec(const NodoBST* n) const {
        if (!n) return 0;
        return 1 + std::max(alturaRec(n->izquierdo.get()), alturaRec(n->derecho.get()));
    }

public:
    ArbolAcademico() = default;

    void insertar(const Estudiante& est) {
        insertarRec(raiz, est);
    }

    bool eliminar(int codigo) {
        return eliminarRec(raiz, codigo);
    }

    std::vector<Estudiante> inOrder() const {
        std::vector<Estudiante> v;
        inOrderRec(raiz.get(), v);
        return v;
    }

    const NodoBST* getRaiz() const {
        return raiz.get();
    }

    int altura() const {
        return alturaRec(raiz.get());
    }

    int size() const {
        return contarRecursivo(raiz.get());
    }

    // Función estática para contar nodos
    static int contarRecursivo(const NodoBST* n) {
        if (!n) return 0;
        return 1 + contarRecursivo(n->izquierdo.get()) + contarRecursivo(n->derecho.get());
    }
};

// ── Funciones de verificación ──────────────────────────────────────────

bool esBST(const NodoBST* n, int mn = INT_MIN, int mx = INT_MAX) {
    if (!n) return true;
    if (n->dato.codigo <= mn || n->dato.codigo >= mx) return false;
    return esBST(n->izquierdo.get(), mn, n->dato.codigo) &&
           esBST(n->derecho.get(), n->dato.codigo, mx);
}

bool esInOrderOrdenado(const ArbolAcademico& a) {
    auto v = a.inOrder();
    return std::is_sorted(v.begin(), v.end(),
        [](const Estudiante& x, const Estudiante& y) {
            return x.codigo < y.codigo;
        });
}

int contarRecursivo(const NodoBST* n) {
    if (!n) return 0;
    return 1 + contarRecursivo(n->izquierdo.get()) + contarRecursivo(n->derecho.get());
}

bool cotaAlturaOK(int altura, int n) {
    if (n == 0) return true;
    int cota = (int)std::ceil(std::log2(n + 1)) - 1;
    return altura >= cota;
}

// ── Actividad 6: Fuzz testing en C++ ─────────────────────────────────────

struct ResultadoFuzz {
    int caso, op;
    std::string accion;
    int codigo;
    bool ok;
    std::string mensaje;

    ResultadoFuzz(int c = 0, int o = 0, const std::string& a = "",
                  int cod = 0, bool oki = true, const std::string& msg = "")
        : caso(c), op(o), accion(a), codigo(cod), ok(oki), mensaje(msg) {}
};

std::vector<ResultadoFuzz> fuzzTest(int nCasos = 500, int nOps = 50, int semilla = 42) {
    std::mt19937 rng(semilla);
    std::vector<ResultadoFuzz> fallos;

    for (int caso = 0; caso < nCasos; caso++) {
        ArbolAcademico arbol;
        std::vector<int> activos;
        std::uniform_int_distribution<int> dist(0, 2);

        for (int op = 0; op < nOps; op++) {
            bool insertar = (dist(rng) != 2) || activos.empty();
            int codigo;

            if (insertar) {
                codigo = 20000000 + caso * 1000 + op;
                Estudiante est(codigo, "Nombre" + std::to_string(codigo),
                              "Apellido", 15.0f, 100, ACTIVO, "2024-I");
                arbol.insertar(est);
                activos.push_back(codigo);
            } else {
                int idx = rng() % activos.size();
                codigo = activos[idx];
                arbol.eliminar(codigo);
                activos.erase(activos.begin() + idx);
            }

            // OBTENER LA RAIZ REAL
            const NodoBST* raiz = arbol.getRaiz();

            // VERIFICACIONES COMPLETAS
            bool ordenadoOK = esInOrderOrdenado(arbol);
            bool bstOK = esBST(raiz);
            bool tamanoOK = contarRecursivo(raiz) == (int)activos.size();
            bool alturaOK = cotaAlturaOK(arbol.altura(), activos.size());

            bool ok = ordenadoOK && bstOK && tamanoOK && alturaOK;

            if (!ok) {
                std::string mensaje;
                if (!ordenadoOK) mensaje += "Orden no valido ";
                if (!bstOK) mensaje += "No es BST ";
                if (!tamanoOK) mensaje += "Tamaño incorrecto ";
                if (!alturaOK) mensaje += "Altura no cumple cota ";

                fallos.emplace_back(caso, op, insertar ? "insertar" : "eliminar",
                                   codigo, ok, mensaje);
            }
        }
    }
    return fallos;
}

int main() {
    std::cout << "=== FUZZ TESTING - ÁRBOL ACADÉMICO ===\n";
    auto fallos = fuzzTest(500, 50);

    int totalOps = 500 * 50;
    std::cout << "Verificaciones ejecutadas: " << totalOps << "\n";
    std::cout << "Fallos detectados: " << fallos.size() << '\n';

    if (fallos.empty()) {
        std::cout << "✅ CERTIFICACION C++ EXITOSA — P1,P3,P4 verificadas ✓\n";
    } else {
        std::cout << "❌ SE DETECTARON FALLOS:\n";
        for (const auto& f : fallos) {
            std::cout << "  Caso " << f.caso << ", Op " << f.op
                      << ": " << f.accion << " " << f.codigo
                      << " -> " << f.mensaje << "\n";
        }
    }

    return 0;
}
