// ── Config ────────────────────────────────────────────────────────────────────
const API = 'http://localhost:8000';

// ── Estado local ─────────────────────────────────────────────────────────────
let todosLosEstudiantes = [];
let codigoEditando = null;

// ── Init ──────────────────────────────────────────────────────────────────────
async function init() {
  await checkHealth();
  await cargarHoja();
  setInterval(checkHealth, 10000);
}

async function checkHealth() {
  try {
    const r = await fetch(`${API}/health`);
    const d = await r.json();
    const el = document.getElementById('db-status');
    const ok = d.firebird === 'conectado';
    el.innerHTML = `<div class="${ok ? 'dot-green' : 'dot-orange'}"></div><span>${ok ? 'Firebird OK' : 'Modo Memoria'}</span>`;
    document.getElementById('undo-label').textContent = `Undo: ${d.historial}`;
    document.getElementById('sb-cola').textContent = d.cola;
  } catch {
    document.getElementById('db-status').innerHTML = `<div class="dot-orange"></div><span>Sin conexión</span>`;
  }
}

// ── Navegación ────────────────────────────────────────────────────────────────
function navTo(panel, btn) {
  document.querySelectorAll('.panel').forEach(p => p.classList.remove('active'));
  document.querySelectorAll('.nav-btn').forEach(b => b.classList.remove('active'));
  document.getElementById(`panel-${panel}`).classList.add('active');
  if (btn) btn.classList.add('active');
  if (panel === 'estadisticas') cargarEstadisticas();
  if (panel === 'cola') cargarCola();
}

// ── Cálculo de promedio en tiempo real (form registro) ────────────────────────
['f-nota1','f-nota2','f-nota3'].forEach(id => {
  document.getElementById(id).addEventListener('input', () => {
    const n1 = parseFloat(document.getElementById('f-nota1').value) || 0;
    const n2 = parseFloat(document.getElementById('f-nota2').value) || 0;
    const n3 = parseFloat(document.getElementById('f-nota3').value) || 0;
    const p = ((n1+n2+n3)/3).toFixed(2);
    document.getElementById('f-promedio').value = isNaN(p) ? '' : p;
  });
});

// ── Hoja de Cálculo ───────────────────────────────────────────────────────────
async function cargarHoja() {
  try {
    const r = await fetch(`${API}/estudiantes`);
    const d = await r.json();
    todosLosEstudiantes = d.data;
    renderTabla(todosLosEstudiantes);
    document.getElementById('total-label').textContent = `${d.total} registros`;
    document.getElementById('sb-total').textContent = d.total;
  } catch {
    toast('No se pudo conectar con la API', 'error');
  }
}

function renderTabla(lista) {
  const tbody = document.getElementById('tabla-body');
  if (!lista.length) {
    tbody.innerHTML = '<tr><td colspan="9" class="empty">Sin registros</td></tr>';
    return;
  }
  tbody.innerHTML = lista.map((e, i) => {
    const pct = (e.promedio / 20 * 100).toFixed(0);
    const ok  = e.promedio >= 10.5;
    const color = e.promedio >= 15 ? 'var(--accent)' : e.promedio >= 11 ? 'var(--warn)' : 'var(--danger)';
    return `
    <tr>
      <td class="mono" style="color:var(--muted)">${i+1}</td>
      <td class="mono">${e.codigo}</td>
      <td>${e.nombre}</td>
      <td class="mono">${e.nota1.toFixed(1)}</td>
      <td class="mono">${e.nota2.toFixed(1)}</td>
      <td class="mono">${e.nota3.toFixed(1)}</td>
      <td>
        <div class="grade-bar">
          <span class="mono" style="min-width:38px">${e.promedio.toFixed(2)}</span>
          <div class="bar-bg"><div class="bar-fill" style="width:${pct}%;background:${color}"></div></div>
        </div>
      </td>
      <td>
        <span class="badge ${ok ? 'badge-green' : 'badge-red'}">${ok ? 'APROBADO' : 'REPROBADO'}</span>
      </td>
      <td>
        <div class="row-actions">
          <button title="Editar" onclick="abrirEditar('${e.codigo}')">✏</button>
          <button class="del" title="Eliminar" onclick="eliminarEstudiante('${e.codigo}')">✕</button>
        </div>
      </td>
    </tr>`;
  }).join('');
}

function filtrarTabla() {
  const q = document.getElementById('search-input').value.toLowerCase();
  const filtrados = todosLosEstudiantes.filter(e =>
    e.codigo.toLowerCase().includes(q) || e.nombre.toLowerCase().includes(q)
  );
  renderTabla(filtrados);
}

// ── Registrar ─────────────────────────────────────────────────────────────────
async function registrarEstudiante() {
  const body = {
    codigo: document.getElementById('f-codigo').value.trim(),
    nombre: document.getElementById('f-nombre').value.trim(),
    nota1:  parseFloat(document.getElementById('f-nota1').value),
    nota2:  parseFloat(document.getElementById('f-nota2').value),
    nota3:  parseFloat(document.getElementById('f-nota3').value),
  };
  if (!body.codigo || !body.nombre || isNaN(body.nota1)) {
    toast('Completa todos los campos', 'error'); return;
  }
  try {
    const r = await fetch(`${API}/estudiantes`, {
      method: 'POST',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify(body)
    });
    const d = await r.json();
    if (!r.ok) { toast(d.detail, 'error'); return; }
    toast(`✔ ${d.data.nombre} registrado · Promedio: ${d.data.promedio}`, 'success');
    limpiarFormRegistro();
    await cargarHoja();
    navTo('hoja', document.querySelector('[data-panel="hoja"]'));
  } catch { toast('Error al conectar con la API', 'error'); }
}

function limpiarFormRegistro() {
  ['f-codigo','f-nombre','f-nota1','f-nota2','f-nota3','f-promedio'].forEach(id =>
    document.getElementById(id).value = '');
}

// ── Buscar ────────────────────────────────────────────────────────────────────
async function buscarEstudiante() {
  const codigo = document.getElementById('b-codigo').value.trim();
  if (!codigo) return;
  try {
    const r = await fetch(`${API}/estudiantes/${codigo}`);
    const d = await r.json();
    const res = document.getElementById('resultado-busqueda');
    if (!r.ok) {
      res.innerHTML = `<div class="form-card" style="border-color:var(--danger)">
        <div style="color:var(--danger)">⚠ ${d.detail}</div>
      </div>`;
      return;
    }
    const ok = d.promedio >= 11;
    const color = d.promedio >= 15 ? 'var(--accent)' : d.promedio >= 11 ? 'var(--warn)' : 'var(--danger)';
    res.innerHTML = `
      <div class="form-card" style="border-color:${color}">
        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:1rem">
          <div>
            <div style="font-weight:800; font-size:1.1rem">${d.nombre}</div>
            <div style="font-family:var(--mono); font-size:0.8rem; color:var(--muted)">${d.codigo}</div>
          </div>
          <span class="badge ${ok ? 'badge-green' : 'badge-red'}">${ok ? 'APROBADO' : 'REPROBADO'}</span>
        </div>
        <div style="display:grid; grid-template-columns:repeat(4,1fr); gap:1rem; text-align:center">
          ${[['Nota 1',d.nota1],['Nota 2',d.nota2],['Nota 3',d.nota3],['Promedio',d.promedio]].map(([l,v]) =>
            `<div>
              <div style="font-size:0.7rem; color:var(--muted); font-family:var(--mono)">${l}</div>
              <div style="font-size:1.5rem; font-weight:800; color:${color}">${v.toFixed(2)}</div>
            </div>`
          ).join('')}
        </div>
        <div style="margin-top:1rem; font-family:var(--mono); font-size:0.75rem; color:var(--muted)">
          🔎 Búsqueda via Tabla Hash · Complejidad O(1)
        </div>
      </div>`;
  } catch { toast('Error al conectar con la API', 'error'); }
}

// ── Editar ────────────────────────────────────────────────────────────────────
function abrirEditar(codigo) {
  const e = todosLosEstudiantes.find(x => x.codigo === codigo);
  if (!e) return;
  codigoEditando = codigo;
  document.getElementById('e-nombre').value = e.nombre;
  document.getElementById('e-nota1').value  = e.nota1;
  document.getElementById('e-nota2').value  = e.nota2;
  document.getElementById('e-nota3').value  = e.nota3;
  document.getElementById('modal-editar').classList.add('open');
}

async function guardarEdicion() {
  const body = {
    nombre: document.getElementById('e-nombre').value.trim() || undefined,
    nota1:  parseFloat(document.getElementById('e-nota1').value),
    nota2:  parseFloat(document.getElementById('e-nota2').value),
    nota3:  parseFloat(document.getElementById('e-nota3').value),
  };
  try {
    const r = await fetch(`${API}/estudiantes/${codigoEditando}`, {
      method: 'PUT',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify(body)
    });
    const d = await r.json();
    if (!r.ok) { toast(d.detail, 'error'); return; }
    toast(`✔ Registro actualizado · Nuevo promedio: ${d.data.promedio}`, 'success');
    cerrarModal('modal-editar');
    await cargarHoja();
  } catch { toast('Error al actualizar', 'error'); }
}

// ── Eliminar ──────────────────────────────────────────────────────────────────
async function eliminarEstudiante(codigo) {
  if (!confirm(`¿Eliminar al estudiante ${codigo}?`)) return;
  try {
    const r = await fetch(`${API}/estudiantes/${codigo}`, { method: 'DELETE' });
    const d = await r.json();
    if (!r.ok) { toast(d.detail, 'error'); return; }
    toast(`✔ ${d.data.nombre} eliminado`, 'success');
    await cargarHoja();
  } catch { toast('Error al eliminar', 'error'); }
}

// ── Ordenamientos ─────────────────────────────────────────────────────────────
async function ordenarPromedio() {
  try {
    const r = await fetch(`${API}/ordenar/promedio`, { method: 'POST' });
    const d = await r.json();
    todosLosEstudiantes = d.data;
    renderTabla(todosLosEstudiantes);
    toast('⬇ Ordenado por Promedio (QuickSort Desc)', 'info');
    navTo('hoja', document.querySelector('[data-panel="hoja"]'));
  } catch { toast('Error al ordenar', 'error'); }
}

async function ordenarCodigo() {
  try {
    const r = await fetch(`${API}/ordenar/codigo`, { method: 'POST' });
    const d = await r.json();
    todosLosEstudiantes = d.data;
    renderTabla(todosLosEstudiantes);
    toast('🔤 Ordenado por Código (MergeSort Asc)', 'info');
    navTo('hoja', document.querySelector('[data-panel="hoja"]'));
  } catch { toast('Error al ordenar', 'error'); }
}

// ── Undo ──────────────────────────────────────────────────────────────────────
async function deshacer() {
  try {
    const r = await fetch(`${API}/undo`, { method: 'POST' });
    const d = await r.json();
    if (!r.ok) { toast(d.detail, 'error'); return; }
    todosLosEstudiantes = d.data;
    renderTabla(todosLosEstudiantes);
    toast('↩ Estado restaurado al punto de control anterior', 'success');
    await checkHealth();
  } catch { toast('Error al deshacer', 'error'); }
}

// ── Cola ──────────────────────────────────────────────────────────────────────
async function cargarCola() {
  try {
    const r = await fetch(`${API}/cola/estado`);
    const d = await r.json();
    const cont = document.getElementById('lista-cola');
    document.getElementById('sb-cola').textContent = d.total;
    if (!d.pendientes.length) {
      cont.innerHTML = '<div class="empty">Cola vacía — no hay estudiantes en espera</div>';
      return;
    }
    cont.innerHTML = d.pendientes.map((e, i) => `
      <div class="cola-item">
        <div style="display:flex; align-items:center; gap:14px">
          <div class="cola-pos ${i===0 ? 'first' : ''}">${i+1}</div>
          <div>
            <div style="font-weight:700">${e.nombre}</div>
            <div style="font-family:var(--mono); font-size:0.75rem; color:var(--muted)">${e.codigo}</div>
          </div>
        </div>
        ${i===0 ? '<span class="badge badge-green">Siguiente</span>' : ''}
      </div>`).join('');
  } catch { }
}

function abrirModalCola() {
  document.getElementById('c-codigo').value = '';
  document.getElementById('c-motivo').value = '';
  document.getElementById('modal-cola').classList.add('open');
}

async function encolarEstudiante() {
  const body = {
    codigo: document.getElementById('c-codigo').value.trim(),
    motivo: document.getElementById('c-motivo').value.trim() || 'Consulta general'
  };
  if (!body.codigo) { toast('Ingresa un código', 'error'); return; }
  try {
    const r = await fetch(`${API}/cola/agregar`, {
      method: 'POST',
      headers: {'Content-Type':'application/json'},
      body: JSON.stringify(body)
    });
    const d = await r.json();
    if (!r.ok) { toast(d.detail, 'error'); return; }
    toast(`🎫 Encolado · ${d.en_cola} en espera`, 'success');
    cerrarModal('modal-cola');
    await cargarCola();
  } catch { toast('Error al encolar', 'error'); }
}

async function atenderEstudiante() {
  try {
    const r = await fetch(`${API}/cola/atender`, { method: 'POST' });
    const d = await r.json();
    if (!r.ok) { toast(d.detail, 'error'); return; }
    toast(`▶ ${d.mensaje} · Restantes: ${d.restantes}`, 'success');
    await cargarCola();
  } catch { toast('Error al atender', 'error'); }
}

// ── Estadísticas ──────────────────────────────────────────────────────────────
async function cargarEstadisticas() {
  try {
    const r = await fetch(`${API}/estadisticas`);
    const d = await r.json();
    document.getElementById('sb-media').textContent = d.promedio_general;
    document.getElementById('stats-grid').innerHTML = `
      <div class="stat-card green">
        <div class="stat-label">Total Estudiantes</div>
        <div class="stat-value">${d.total_estudiantes}</div>
      </div>
      <div class="stat-card orange">
        <div class="stat-label">Promedio General</div>
        <div class="stat-value">${d.promedio_general}</div>
      </div>
      <div class="stat-card purple">
        <div class="stat-label">Nota Máxima</div>
        <div class="stat-value">${d.nota_maxima.toFixed(2)}</div>
      </div>
      <div class="stat-card warn">
        <div class="stat-label">Nota Mínima</div>
        <div class="stat-value">${d.nota_minima.toFixed(2)}</div>
      </div>
      <div class="stat-card green">
        <div class="stat-label">Aprobados</div>
        <div class="stat-value">${d.aprobados}</div>
      </div>
      <div class="stat-card red">
        <div class="stat-label">Desaprobados</div>
        <div class="stat-value">${d.desaprobados}</div>
      </div>
      <div class="stat-card purple" style="grid-column:1/-1">
        <div class="stat-label">Tasa de Aprobación</div>
        <div style="display:flex; align-items:center; gap:16px; margin-top:8px">
          <div class="stat-value">${d.tasa_aprobacion}%</div>
          <div class="bar-bg" style="flex:1; height:8px">
            <div class="bar-fill" style="width:${d.tasa_aprobacion}%;background:var(--accent3)"></div>
          </div>
        </div>
        <div style="margin-top:8px; font-family:var(--mono); font-size:0.7rem; color:var(--muted)">
          Calculado via suma_recursiva() O(n) · Stack frames acumulados
        </div>
      </div>`;
  } catch { toast('Error al cargar estadísticas', 'error'); }
}

// ── Utilidades ────────────────────────────────────────────────────────────────
function cerrarModal(id) {
  document.getElementById(id).classList.remove('open');
}

document.querySelectorAll('.modal-overlay').forEach(m => {
  m.addEventListener('click', e => { if (e.target === m) m.classList.remove('open'); });
});

function toast(msg, type = 'info') {
  const c = document.getElementById('toast-container');
  const t = document.createElement('div');
  t.className = `toast ${type}`;
  const icons = { success: '✔', error: '✕', info: 'ℹ' };
  t.innerHTML = `<span>${icons[type]||'ℹ'}</span><span>${msg}</span>`;
  c.appendChild(t);
  setTimeout(() => t.remove(), 3500);
}

// ── Start ─────────────────────────────────────────────────────────────────────
init();