"""
============================================================
Backend - Mini Hoja de Cálculo Académica
FastAPI + Firebird Driver
EPIS - Estructuras de Datos y Algoritmos
============================================================
Todas las estructuras de datos del profesor están implementadas
aquí en memoria (para velocidad) y sincronizadas con Firebird
(para persistencia).
"""

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field
from typing import Optional
from collections import deque
from copy import deepcopy
import firebird.driver as fb
import os

# ─── Configuración ────────────────────────────────────────────────────────────

DB_PATH = r"C:\2026 - I\Algoritmos y Estructura de Datos\Practica Final - Codigo\BASE.FDB"
DB_USER     = os.getenv("FB_USER",     "SYSDBA")
DB_PASSWORD = os.getenv("FB_PASSWORD", "masterkey")
DB_HOST     = os.getenv("FB_HOST",     "localhost")

app = FastAPI(
    title="Mini Hoja de Cálculo Académica",
    description="EPIS - Estructuras de Datos y Algoritmos",
    version="2.0.0"
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

# ─── Estructuras de Datos en Memoria (igual que el código del profesor) ───────

hoja: list[dict]              = []   # Lista Dinámica principal
indice_hash: dict[str, int]   = {}   # Tabla Hash: código → índice en hoja
historial: list[list[dict]]   = []   # Pila (Stack) para Undo
cola_atencion: deque[str]     = deque()  # Cola FIFO de atención

# ─── Modelos Pydantic ─────────────────────────────────────────────────────────

class EstudianteIn(BaseModel):
    codigo:  str   = Field(..., example="2024006")
    nombre:  str   = Field(..., example="Rosa Mamani Quispe")
    nota1:   float = Field(..., ge=0, le=20)
    nota2:   float = Field(..., ge=0, le=20)
    nota3:   float = Field(..., ge=0, le=20)

class EstudianteUpdate(BaseModel):
    nombre:  Optional[str]   = None
    nota1:   Optional[float] = Field(None, ge=0, le=20)
    nota2:   Optional[float] = Field(None, ge=0, le=20)
    nota3:   Optional[float] = Field(None, ge=0, le=20)

class ColaRequest(BaseModel):
    codigo: str
    motivo: Optional[str] = "Consulta general"

# ─── Utilidades internas ──────────────────────────────────────────────────────

def calcular_promedio(n1: float, n2: float, n3: float) -> float:
    return round((n1 + n2 + n3) / 3.0, 2)

def actualizar_hash():
    """Reconstruye el índice hash O(n) tras cualquier mutación."""
    indice_hash.clear()
    for idx, e in enumerate(hoja):
        indice_hash[e["codigo"]] = idx

def guardar_historial():
    """Snapshot profundo del estado actual → apila en Stack para Undo."""
    historial.append(deepcopy(hoja))

def get_connection():
    return fb.connect(
        database=DB_PATH,
        user=DB_USER,
        password=DB_PASSWORD
    )

# ─── Algoritmos de Ordenamiento (del profesor, mejorados) ────────────────────

def quicksort_desc(lista: list[dict]) -> list[dict]:
    """QuickSort descendente por promedio. O(n log n) caso promedio."""
    if len(lista) <= 1:
        return lista
    pivote = lista[len(lista) // 2]   # Pivote central → evita peor caso en datos ordenados
    izq    = [x for x in lista if x["promedio"] >  pivote["promedio"]]
    igual  = [x for x in lista if x["promedio"] == pivote["promedio"]]
    der    = [x for x in lista if x["promedio"] <  pivote["promedio"]]
    return quicksort_desc(izq) + igual + quicksort_desc(der)

def merge(izq: list[dict], der: list[dict]) -> list[dict]:
    """Fusión estable para MergeSort. O(n)."""
    res, i, j = [], 0, 0
    while i < len(izq) and j < len(der):
        if izq[i]["codigo"] <= der[j]["codigo"]:
            res.append(izq[i]); i += 1
        else:
            res.append(der[j]); j += 1
    res.extend(izq[i:])
    res.extend(der[j:])
    return res

def merge_sort_asc(lista: list[dict]) -> list[dict]:
    """MergeSort ascendente por código. O(n log n) garantizado."""
    if len(lista) <= 1:
        return lista
    mid = len(lista) // 2
    return merge(merge_sort_asc(lista[:mid]), merge_sort_asc(lista[mid:]))

def suma_recursiva(i: int) -> float:
    """Suma de promedios de forma recursiva pura. O(n)."""
    if i == len(hoja):
        return 0.0
    return hoja[i]["promedio"] + suma_recursiva(i + 1)

# ─── Carga inicial desde Firebird ─────────────────────────────────────────────

def cargar_desde_db():
    """Sincroniza la lista dinámica en memoria desde Firebird al iniciar."""
    global hoja
    try:
        con = get_connection()
        cur = con.cursor()
        cur.execute("""
            SELECT CODIGO, NOMBRE, NOTA1, NOTA2, NOTA3, PROMEDIO
            FROM ESTUDIANTES
            ORDER BY CODIGO
        """)
        hoja = [
            {
                "codigo":   row[0].strip(),
                "nombre":   row[1].strip(),
                "nota1":    row[2],
                "nota2":    row[3],
                "nota3":    row[4],
                "promedio": row[5]
            }
            for row in cur.fetchall()
        ]
        actualizar_hash()
        cur.close()
        con.close()
        print(f"[DB] {len(hoja)} registros cargados desde Firebird.")
    except Exception as ex:
        print(f"[DB WARNING] No se pudo conectar a Firebird: {ex}")
        print("[DB] Iniciando con datos de muestra en memoria...")
        hoja.extend([
            {"codigo": "202401", "nombre": "Juan Mamani Quispe",    "nota1": 14, "nota2": 16, "nota3": 15, "promedio": 15.00},
            {"codigo": "202402", "nombre": "María Quispe Flores",   "nota1": 18, "nota2": 17, "nota3": 19, "promedio": 18.00},
            {"codigo": "202403", "nombre": "Carlos Condori Mamani", "nota1": 11, "nota2": 13, "nota3": 12, "promedio": 12.00},
            {"codigo": "202404", "nombre": "Ana Huanca Torres",     "nota1": 16, "nota2": 15, "nota3": 17, "promedio": 16.00},
            {"codigo": "202405", "nombre": "Pedro Lazo Vargas",     "nota1":  9, "nota2": 10, "nota3":  8, "promedio":  9.00},
        ])
        actualizar_hash()

@app.on_event("startup")
async def startup():
    cargar_desde_db()

# ─── Endpoints ────────────────────────────────────────────────────────────────

@app.get("/estudiantes", summary="Obtener todos los estudiantes")
def get_estudiantes():
    """Retorna la Lista Dinámica completa. O(1) — ya está en memoria."""
    return {"data": hoja, "total": len(hoja)}

@app.get("/estudiantes/{codigo}", summary="Buscar estudiante por código (Hash O(1))")
def get_estudiante(codigo: str):
    """Búsqueda indexada en Tabla Hash. O(1) promedio."""
    if codigo not in indice_hash:
        raise HTTPException(status_code=404, detail=f"Código '{codigo}' no registrado.")
    return hoja[indice_hash[codigo]]

@app.post("/estudiantes", summary="Registrar nuevo estudiante")
def registrar_estudiante(data: EstudianteIn):
    """
    Inserta en Lista Dinámica + Tabla Hash + Firebird.
    Guarda snapshot en Stack antes de mutar.
    """
    if data.codigo in indice_hash:
        raise HTTPException(status_code=409, detail="Código duplicado. Clave primaria ya existe.")

    promedio = calcular_promedio(data.nota1, data.nota2, data.nota3)
    estudiante = {
        "codigo":   data.codigo,
        "nombre":   data.nombre,
        "nota1":    data.nota1,
        "nota2":    data.nota2,
        "nota3":    data.nota3,
        "promedio": promedio
    }

    guardar_historial()
    hoja.append(estudiante)
    actualizar_hash()

    # Persistir en Firebird
    try:
        con = get_connection()
        cur = con.cursor()
        cur.execute("""
            INSERT INTO ESTUDIANTES (CODIGO, NOMBRE, NOTA1, NOTA2, NOTA3, PROMEDIO)
            VALUES (?, ?, ?, ?, ?, ?)
        """, (data.codigo, data.nombre, data.nota1, data.nota2, data.nota3, promedio))
        con.commit()
        cur.close()
        con.close()
    except Exception as ex:
        print(f"[DB] Error al persistir: {ex}")

    return {"mensaje": "Estudiante registrado correctamente.", "data": estudiante}

@app.put("/estudiantes/{codigo}", summary="Modificar estudiante (guarda Undo)")
def modificar_estudiante(codigo: str, data: EstudianteUpdate):
    """Modifica un registro. Guarda estado previo en Stack para revertir."""
    if codigo not in indice_hash:
        raise HTTPException(status_code=404, detail="Código no encontrado.")

    guardar_historial()
    idx = indice_hash[codigo]
    e = hoja[idx]
    cambios = {}

    if data.nombre is not None:
        cambios["nombre_ant"] = e["nombre"]
        e["nombre"] = data.nombre

    recalcular = False
    for campo, val in [("nota1", data.nota1), ("nota2", data.nota2), ("nota3", data.nota3)]:
        if val is not None:
            cambios[f"{campo}_ant"] = e[campo]
            e[campo] = val
            recalcular = True

    if recalcular:
        e["promedio"] = calcular_promedio(e["nota1"], e["nota2"], e["nota3"])

    # Persistir en Firebird
    try:
        con = get_connection()
        cur = con.cursor()
        cur.execute("""
            UPDATE ESTUDIANTES
            SET NOMBRE=?, NOTA1=?, NOTA2=?, NOTA3=?, PROMEDIO=?
            WHERE CODIGO=?
        """, (e["nombre"], e["nota1"], e["nota2"], e["nota3"], e["promedio"], codigo))
        # Registrar en historial de auditoría
        for campo, val_ant in cambios.items():
            cur.execute("""
                INSERT INTO HISTORIAL_CAMBIOS (ID_HISTORIAL, CODIGO, CAMPO_MOD, VALOR_ANT, VALOR_NUE)
                VALUES (0, ?, ?, ?, ?)
            """, (codigo, campo, str(val_ant), "modificado"))
        con.commit()
        cur.close()
        con.close()
    except Exception as ex:
        print(f"[DB] Error al actualizar: {ex}")

    return {"mensaje": "Registro actualizado.", "data": e}

@app.delete("/estudiantes/{codigo}", summary="Eliminar estudiante")
def eliminar_estudiante(codigo: str):
    """Elimina de Lista Dinámica, Tabla Hash y Firebird."""
    if codigo not in indice_hash:
        raise HTTPException(status_code=404, detail="Código no encontrado.")

    guardar_historial()
    idx = indice_hash[codigo]
    eliminado = hoja.pop(idx)
    actualizar_hash()

    try:
        con = get_connection()
        cur = con.cursor()
        cur.execute("DELETE FROM ESTUDIANTES WHERE CODIGO = ?", (codigo,))
        con.commit()
        cur.close()
        con.close()
    except Exception as ex:
        print(f"[DB] Error al eliminar: {ex}")

    return {"mensaje": f"Estudiante '{codigo}' eliminado.", "data": eliminado}

@app.post("/ordenar/promedio", summary="QuickSort descendente por promedio")
def ordenar_promedio():
    """Aplica QuickSort con pivote central. Guarda estado previo en Stack."""
    global hoja
    if not hoja:
        raise HTTPException(status_code=400, detail="No hay datos.")
    guardar_historial()
    hoja = quicksort_desc(hoja)
    actualizar_hash()
    return {"mensaje": "Ordenado por Promedio (QuickSort Desc).", "data": hoja}

@app.post("/ordenar/codigo", summary="MergeSort ascendente por código")
def ordenar_codigo():
    """Aplica MergeSort estable. Garantiza O(n log n) incluso en peor caso."""
    global hoja
    if not hoja:
        raise HTTPException(status_code=400, detail="No hay datos.")
    guardar_historial()
    hoja = merge_sort_asc(hoja)
    actualizar_hash()
    return {"mensaje": "Ordenado por Código (MergeSort Asc).", "data": hoja}

@app.post("/undo", summary="Deshacer última operación (Stack LIFO)")
def deshacer():
    """
    Extrae el último snapshot del Stack y restaura el estado.
    O(1) para C++ / O(n) para Python por deepcopy.
    """
    global hoja
    if not historial:
        raise HTTPException(status_code=400, detail="No hay acciones para deshacer.")
    hoja = historial.pop()
    actualizar_hash()
    return {"mensaje": "Estado restaurado al punto de control anterior.", "data": hoja}

@app.get("/undo/disponible", summary="¿Hay acciones para deshacer?")
def undo_disponible():
    return {"disponible": len(historial) > 0, "pasos": len(historial)}

@app.post("/cola/agregar", summary="Encolar estudiante para atención (FIFO)")
def encolar(req: ColaRequest):
    """Inserta en Cola FIFO. O(1)."""
    if req.codigo not in indice_hash:
        raise HTTPException(status_code=404, detail="Código no registrado.")
    cola_atencion.append(req.codigo)

    try:
        con = get_connection()
        cur = con.cursor()
        cur.execute("""
            INSERT INTO COLA_ATENCION (ID_COLA, CODIGO, MOTIVO)
            VALUES (0, ?, ?)
        """, (req.codigo, req.motivo))
        con.commit()
        cur.close()
        con.close()
    except Exception as ex:
        print(f"[DB] Error al encolar: {ex}")

    return {"mensaje": "Estudiante encolado.", "en_cola": len(cola_atencion)}

@app.post("/cola/atender", summary="Atender siguiente estudiante (dequeue)")
def atender():
    """Extrae el primero de la Cola FIFO. O(1)."""
    if not cola_atencion:
        raise HTTPException(status_code=400, detail="Cola vacía.")
    codigo = cola_atencion.popleft()
    idx = indice_hash.get(codigo)
    if idx is None:
        return {"mensaje": "Estudiante ya no está en la hoja.", "codigo": codigo}
    return {
        "mensaje": f"Atendiendo a: {hoja[idx]['nombre']}",
        "estudiante": hoja[idx],
        "restantes": len(cola_atencion)
    }

@app.get("/cola/estado", summary="Ver estado de la cola de atención")
def estado_cola():
    pendientes = []
    for cod in cola_atencion:
        if cod in indice_hash:
            pendientes.append(hoja[indice_hash[cod]])
    return {"pendientes": pendientes, "total": len(cola_atencion)}

@app.get("/estadisticas", summary="Estadísticas con acumulación recursiva")
def estadisticas():
    """Usa suma_recursiva() pura (O(n)) para calcular la media del cohorte."""
    if not hoja:
        raise HTTPException(status_code=400, detail="Sin datos.")

    import sys
    sys.setrecursionlimit(max(1000, len(hoja) * 2))

    suma    = suma_recursiva(0)
    media   = round(suma / len(hoja), 2)
    notas   = [e["promedio"] for e in hoja]
    aprobados   = sum(1 for n in notas if n >= 11)
    desaprobados = len(notas) - aprobados

    return {
        "total_estudiantes": len(hoja),
        "promedio_general":  media,
        "nota_maxima":       max(notas),
        "nota_minima":       min(notas),
        "aprobados":         aprobados,
        "desaprobados":      desaprobados,
        "tasa_aprobacion":   round(aprobados / len(hoja) * 100, 1)
    }

@app.get("/health", summary="Estado del servidor")
def health():
    db_ok = False
    try:
        con = get_connection()
        con.close()
        db_ok = True
    except:
        pass
    return {
        "api":        "online",
        "firebird":   "conectado" if db_ok else "sin conexión (modo memoria)",
        "registros":  len(hoja),
        "historial":  len(historial),
        "cola":       len(cola_atencion)
    }