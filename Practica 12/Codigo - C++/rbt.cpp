
// ── rbt.cpp — Clase ArbolElectoral en C++17 ─────────────────────────────
#include "rbt.hpp"

class ArbolElectoral {
    NodoRBT* NIL;
    NodoRBT* raiz;
    std::vector<NodoRBT*> todos;   // para liberar memoria al final

    void rotIzq(NodoRBT* x) {
        NodoRBT* y = x->derecho;
        x->derecho = y->izquierdo;
        if (y->izquierdo != NIL) y->izquierdo->padre = x;
        y->padre = x->padre;
        if (x->padre == NIL)            raiz = y;
        else if (x == x->padre->izquierdo) x->padre->izquierdo = y;
        else                                 x->padre->derecho = y;
        y->izquierdo = x; x->padre = y;
    }
    void rotDer(NodoRBT* y) {
        NodoRBT* x = y->izquierdo;
        y->izquierdo = x->derecho;
        if (x->derecho != NIL) x->derecho->padre = y;
        x->padre = y->padre;
        if (y->padre == NIL)           raiz = x;
        else if (y == y->padre->derecho) y->padre->derecho = x;
        else                               y->padre->izquierdo = x;
        x->derecho = y; y->padre = x;
    }

    void fixInsertar(NodoRBT* z) {
        while (z->padre->color == Color::ROJO) {
            if (z->padre == z->padre->padre->izquierdo) {
                NodoRBT* tio = z->padre->padre->derecho;
                if (tio->color == Color::ROJO) {
                    z->padre->color = tio->color = Color::NEGRO;
                    z->padre->padre->color = Color::ROJO; z = z->padre->padre;
                } else {
                    if (z == z->padre->derecho) { z = z->padre; rotIzq(z); }
                    z->padre->color = Color::NEGRO;
                    z->padre->padre->color = Color::ROJO;
                    rotDer(z->padre->padre);
                }
            } else {  // simétrico
                NodoRBT* tio = z->padre->padre->izquierdo;
                if (tio->color == Color::ROJO) {
                    z->padre->color = tio->color = Color::NEGRO;
                    z->padre->padre->color = Color::ROJO; z = z->padre->padre;
                } else {
                    if (z == z->padre->izquierdo) { z = z->padre; rotDer(z); }
                    z->padre->color = Color::NEGRO;
                    z->padre->padre->color = Color::ROJO;
                    rotIzq(z->padre->padre);
                }
            }
        }
        raiz->color = Color::NEGRO;
    }

public:
    ArbolElectoral() {
        NIL = new NodoRBT(); NIL->color = Color::NEGRO;
        NIL->izquierdo = NIL->derecho = NIL->padre = NIL;
        raiz = NIL; todos.push_back(NIL);
    }
    ~ArbolElectoral() { for (auto* n : todos) delete n; }

    void insertar(Votante v) {
        NodoRBT* z = new NodoRBT();
        z->votante = v; z->izquierdo = z->derecho = z->padre = NIL;
        todos.push_back(z);
        NodoRBT *y = NIL, *x = raiz;
        while (x != NIL) {
            y = x;
            x = (v.dni < x->votante.dni) ? x->izquierdo : x->derecho;
        }
        z->padre = y;
        if (y == NIL)                   raiz = z;
        else if (v.dni < y->votante.dni) y->izquierdo = z;
        else                              y->derecho   = z;
        fixInsertar(z);
        }

    NodoRBT* buscar(const std::string& dni) const {
        NodoRBT* x = raiz;
        while (x != NIL && x->votante.dni != dni)
            x = (dni < x->votante.dni) ? x->izquierdo : x->derecho;
        return x == NIL ? nullptr : x;
    }

    bool esRBTValido() const {
        return raiz->color == Color::NEGRO && p4(raiz) && p5(raiz) != -1;
    }
private:
    bool p4(NodoRBT* n) const {
        if (n == NIL) return true;
        if (n->color==Color::ROJO &&
           (n->izquierdo->color==Color::ROJO || n->derecho->color==Color::ROJO))
            return false;
        return p4(n->izquierdo) && p4(n->derecho);
    }
    int p5(NodoRBT* n) const {
        if (n == NIL) return 0;
        int bl = p5(n->izquierdo), br = p5(n->derecho);
        if (bl==-1 || br==-1 || bl!=br) return -1;
        return bl + (n->color==Color::NEGRO ? 1 : 0);
    }
};

int main() {
    ArbolElectoral padron;
    padron.insertar({"70512340","Mamani Quispe, J.","Ing. Sistemas",true});
    padron.insertar({"70512100","Huanca Apaza, M.", "Ing. Civil",   true});
    padron.insertar({"70512700","Condori Flores, P.","Medicina",    true});
    padron.insertar({"70512050","Ticona Lupaca, R.", "Contabilidad",false});
    padron.insertar({"70512900","Pari Choque, L.",   "Agronomia",   true});
    std::cout << "RBT valido tras insercion: " << padron.esRBTValido() << '\n';
    auto* v = padron.buscar("70512700");
    std::cout << "Buscar 70512700: " << (v ? v->votante.nombre : "no encontrado") << '\n';
    return 0;
}
