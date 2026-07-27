
#include "ArbolAcademico.hpp"
namespace una_puno {
class ArbolAcademico {
public:
    ArbolAcademico() = default;    // constructor por defecto
    // ── INSERTAR ────────────────────────────────────────────────────────
    void insertar(Estudiante e) {
        insertar_(raiz, std::move(e));
    }
private:
    std::unique_ptr<NodoBST> raiz;   // raíz del árbol
    // Versión recursiva interna (recibe referencia al unique_ptr)
    void insertar_(std::unique_ptr<NodoBST>& nodo, Estudiante e) {
        if (!nodo) {                           // posición vacía encontrada
            nodo = std::make_unique<NodoBST>(std::move(e));
            return;
        }
        if (e.codigo < nodo->dato.codigo)
            insertar_(nodo->izquierdo, std::move(e));
        else if (e.codigo > nodo->dato.codigo)
            insertar_(nodo->derecho, std::move(e));
        else
            throw std::runtime_error("Codigo duplicado: " +
std::to_string(e.codigo));
    }
public:
    // ── IN-ORDER: izquierdo → raíz → derecho ────────────────────────────
    std::vector<Estudiante> inOrder() const {
        std::vector<Estudiante> resultado;
        inOrder_(raiz.get(), resultado);
        return resultado;
    }
private:
    void inOrder_(const NodoBST* n, std::vector<Estudiante>& r) const {
        if (!n) return;
        inOrder_(n->izquierdo.get(), r);   // 1. visitar izquierda
        r.push_back(n->dato);               // 2. visitar raíz
        inOrder_(n->derecho.get(), r);      // 3. visitar derecha
    }
public:
    // ── PRE-ORDER: raíz → izquierdo → derecho ───────────────────────────
    std::vector<Estudiante> preOrder() const {
        std::vector<Estudiante> resultado;
        preOrder_(raiz.get(), resultado);
        return resultado;
    }
private:
    void preOrder_(const NodoBST* n, std::vector<Estudiante>& r) const {
        if (!n) return;
        r.push_back(n->dato);               // 1. raíz primero
        preOrder_(n->izquierdo.get(), r);
        preOrder_(n->derecho.get(), r);
    }
public:
    std::vector<Estudiante> bfs() const {
        std::vector<Estudiante> resultado;
        if (!raiz) return resultado;
        std::queue<const NodoBST*> cola;
        cola.push(raiz.get());
        while (!cola.empty()) {
            const NodoBST* curr = cola.front(); cola.pop();
            resultado.push_back(curr->dato);
            if (curr->izquierdo) cola.push(curr->izquierdo.get());
            if (curr->derecho)   cola.push(curr->derecho.get());
        }
        return resultado;
    }
    int altura() const { return altura_(raiz.get()); }
    bool estaVacio() const { return raiz == nullptr; }
private:
    int altura_(const NodoBST* n) const {
        if (!n) return -1;
        return 1 + std::max(altura_(n->izquierdo.get()),
                             altura_(n->derecho.get()));
    }
};
} // namespace una_puno

// ── ArbolAcademico.cpp (parte 2: buscar y eliminar) ────────────────────
    // ── BUSCAR ──────────────────────────────────────────────────────────
    std::optional<Estudiante> buscar(int codigo) const {
        const NodoBST* nodo = buscar_(raiz.get(), codigo);
        if (nodo) return nodo->dato;
        return std::nullopt;    // equivalente a return None en Python
    }
private:
    const NodoBST* buscar_(const NodoBST* n, int cod) const {
        if (!n || n->dato.codigo == cod) return n;
        if (cod < n->dato.codigo)
            return buscar_(n->izquierdo.get(), cod);
        return buscar_(n->derecho.get(), cod);
    }
public:
    // ── ELIMINAR ────────────────────────────────────────────────────────
    void eliminar(int codigo) {
        if (!buscar(codigo))
            throw std::runtime_error("Codigo no encontrado: " +
std::to_string(codigo));
        raiz = eliminar_(std::move(raiz), codigo);
    }
private:
    std::unique_ptr<NodoBST> eliminar_(
            std::unique_ptr<NodoBST> nodo, int cod) {
        if (!nodo) return nullptr;
        if (cod < nodo->dato.codigo)
            nodo->izquierdo = eliminar_(std::move(nodo->izquierdo), cod);
        else if (cod > nodo->dato.codigo)
            nodo->derecho   = eliminar_(std::move(nodo->derecho),   cod);
        else {
            // ── Tres casos ─────────────────────────────────────────────
            if (!nodo->izquierdo)          // Caso 1/2: sin hijo izquierdo
                return std::move(nodo->derecho);
            if (!nodo->derecho)            // Caso 2: sin hijo derecho
                return std::move(nodo->izquierdo);
            // Caso 3: dos hijos → buscar sucesor in-order (mínimo der.)
            NodoBST* suc    = minimo_(nodo->derecho.get());
            nodo->dato      = suc->dato;   // copiar datos del sucesor
            nodo->derecho   = eliminar_(std::move(nodo->derecho),
                                        suc->dato.codigo);
        }
        return nodo;
    }
    NodoBST* minimo_(NodoBST* n) const {
        while (n->izquierdo) n = n->izquierdo.get();
        return n;
    }
// ── ArbolAcademico.cpp (parte 3: consultas, estadísticas, impresión) ────
    // ── CONSULTA POR RANGO DE PPA ────────────────────────────────────────
    std::vector<Estudiante> porRangoPPA(float ppa_min,
                                        float ppa_max = 20.0f) const {
        auto todos = inOrder();                   // ya en orden por código
        std::vector<Estudiante> resultado;
        std::copy_if(todos.begin(), todos.end(),
                     std::back_inserter(resultado),
                     [ppa_min, ppa_max](const Estudiante& e){
                         return e.ppa >= ppa_min && e.ppa <= ppa_max;
                     });
        return resultado;
    }
    // ── ESTADÍSTICAS ─────────────────────────────────────────────────────
    void estadisticas() const {
        auto todos = inOrder();
        if (todos.empty()) { std::cout << "Arbol vacio\n"; return; }
        float suma = 0.0f, mn = 20.0f, mx = 0.0f;
        int   activos = 0;
        for (const auto& e : todos) {
            suma += e.ppa;
            if (e.ppa < mn) mn = e.ppa;
            if (e.ppa > mx) mx = e.ppa;
            if (e.estado == EstadoAcademico::ACTIVO) activos++;
        }
        std::cout << std::fixed << std::setprecision(2)
                  << "  Total nodos  : " << todos.size()    << '\n'
                  << "  Altura       : " << altura()         << '\n'
                  << "  PPA promedio : " << suma/todos.size()<< '\n'
                  << "  PPA minimo   : " << mn               << '\n'
                  << "  PPA maximo   : " << mx               << '\n'
                  << "  Activos      : " << activos           << '\n';
    }
    // ── IMPRESIÓN ASCII del árbol ─────────────────────────────────────────
    void imprimirArbol() const {
        std::cout << "\n-- Estructura del BST --\n";
        imprimir_(raiz.get(), "", false);
    }
private:
    void imprimir_(const NodoBST* n, std::string prefix,
                   bool isLeft) const {
        if (!n) return;
        std::string conector = isLeft ? "+-- " : "`-- ";
        std::cout << prefix << conector
                  << n->dato.codigo << " [PPA:"
                  << std::fixed << std::setprecision(1)
                  << n->dato.ppa << "]\n";
        std::string ext = isLeft ? "|   " : "    ";
        imprimir_(n->izquierdo.get(), prefix + ext, true);
        imprimir_(n->derecho.get(),   prefix + ext, false);
    }
};   // fin clase ArbolAcademico
} // namespace una_puno
