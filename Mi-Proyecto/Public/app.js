'use strict';

const formAlumno      = document.querySelector('#form-alumno');
const tbody           = document.querySelector('#cuerpo-tabla');
const btnActualizar   = document.querySelector('#btn-actualizar');
const apiResultado    = document.querySelector('#api-resultado');
const tablaEstado     = document.querySelector('#tabla-estado');
const tituloFormulario = document.querySelector('#titulo-formulario');
const btnSubmit       = document.querySelector('#btn-submit');

let modoEdicion       = false;
let matriculaEditando = null;
let btnCancelar       = null;

async function cargarAlumnos() {
  try {
    const res = await fetch('/api/alumnos');
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const lista = await res.json();
    renderizarTabla(lista);
    if (tablaEstado) tablaEstado.textContent = `${lista.length} alumno(s) cargado(s).`;
  } catch (err) {
    console.error(err);
    if (tablaEstado) tablaEstado.textContent = `Error al cargar: ${err.message}`;
  }
}

function renderizarTabla(lista) {
  if (!tbody) return;
  tbody.innerHTML = '';

  if (!lista || lista.length === 0) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = 4;
    td.className = 'vacio';
    td.textContent = 'Sin alumnos registrados';
    tr.appendChild(td);
    tbody.appendChild(tr);
    return;
  }

  lista.forEach((a) => {
    const tr = document.createElement('tr');
    tr.dataset.matricula = a.matricula;

    const tdMat = document.createElement('td');
    tdMat.textContent = a.matricula;

    const tdNom = document.createElement('td');
    tdNom.textContent = a.nombre;

    const tdEdad = document.createElement('td');
    tdEdad.textContent = a.edad;

    const tdAcciones = document.createElement('td');
    tdAcciones.className = 'acciones';

    const btnEditar = document.createElement('button');
    btnEditar.textContent = 'Editar';
    btnEditar.dataset.accion = 'editar';
    btnEditar.dataset.matricula = a.matricula;

    const btnEliminar = document.createElement('button');
    btnEliminar.textContent = 'Eliminar';
    btnEliminar.dataset.accion = 'eliminar';
    btnEliminar.dataset.matricula = a.matricula;

    tdAcciones.appendChild(btnEditar);
    tdAcciones.appendChild(btnEliminar);

    tr.appendChild(tdMat);
    tr.appendChild(tdNom);
    tr.appendChild(tdEdad);
    tr.appendChild(tdAcciones);
    tbody.appendChild(tr);
  });
}

if (tbody) {
  tbody.addEventListener('click', (e) => {
    const boton = e.target.closest('button[data-accion]');
    if (!boton) return;

    const matricula = boton.dataset.matricula;
    const accion = boton.dataset.accion;

    if (accion === 'editar') editarAlumno(matricula);
    if (accion === 'eliminar') eliminarAlumno(matricula);
  });
}

function editarAlumno(matricula) {
  if (!tbody) return;

  const fila = [...tbody.querySelectorAll('tr')].find(
    (tr) => tr.children[0]?.textContent === matricula
  );
  if (!fila) return;

  document.querySelector('#nombre').value = fila.children[1].textContent;
  document.querySelector('#edad').value = fila.children[2].textContent;
  document.querySelector('#matricula').value = matricula;

  modoEdicion = true;
  matriculaEditando = matricula;

  if (tituloFormulario) tituloFormulario.textContent = 'Editar alumno';
  if (btnSubmit) btnSubmit.textContent = 'Guardar cambios';

  const matInput = document.querySelector('#matricula');
  if (matInput) matInput.readOnly = true;

  mostrarBotonCancelar(true);

  if (apiResultado) {
    apiResultado.textContent = `Editando matrícula ${matricula}...`;
    apiResultado.classList.remove('error');
  }
}

function salirModoEdicion() {
  modoEdicion = false;
  matriculaEditando = null;

  const matInput = document.querySelector('#matricula');
  if (matInput) matInput.readOnly = false;

  if (tituloFormulario) tituloFormulario.textContent = 'Registrar alumno';
  if (btnSubmit) btnSubmit.textContent = 'Registrar';

  mostrarBotonCancelar(false);
}

function mostrarBotonCancelar(visible) {
  if (!formAlumno) return;

  if (!btnCancelar) {
    btnCancelar = document.querySelector('#btn-cancelar-edicion');

    if (!btnCancelar) {
      btnCancelar = document.createElement('button');
      btnCancelar.type = 'button';
      btnCancelar.id = 'btn-cancelar-edicion';
      btnCancelar.textContent = 'Cancelar';
      btnCancelar.style.marginLeft = '0.5rem';

      const submitBtn = formAlumno.querySelector('button[type="submit"]');
      if (submitBtn) {
        submitBtn.insertAdjacentElement('afterend', btnCancelar);
      } else {
        formAlumno.appendChild(btnCancelar);
      }

      btnCancelar.addEventListener('click', () => {
        formAlumno.reset();
        salirModoEdicion();
        if (tablaEstado) tablaEstado.textContent = 'Edición cancelada.';
      });
    }
  }

  btnCancelar.style.display = visible ? 'inline-block' : 'none';
}

if (formAlumno) {
  formAlumno.addEventListener('submit', async (e) => {
    e.preventDefault();

    const datos = {
      nombre: document.querySelector('#nombre').value.trim(),
      edad: Number(document.querySelector('#edad').value),
      matricula: document.querySelector('#matricula').value.trim(),
    };

    if (!datos.nombre || !datos.edad || !datos.matricula) {
      if (apiResultado) {
        apiResultado.textContent = 'Completa nombre, edad y matrícula.';
        apiResultado.classList.add('error');
      }
      return;
    }

    const url = modoEdicion
      ? `/api/alumnos/${encodeURIComponent(matriculaEditando)}`
      : '/api/alumnos';
    const method = modoEdicion ? 'PUT' : 'POST';

    try {
      const res = await fetch(url, {
        method,
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(datos),
      });

      if (!res.ok) throw new Error(`HTTP ${res.status}`);

      if (apiResultado) {
        apiResultado.textContent = `Servidor respondió: ${await res.text()}`;
        apiResultado.classList.remove('error');
      }

      salirModoEdicion();
      formAlumno.reset();
      await cargarAlumnos();
    } catch (err) {
      if (apiResultado) {
        apiResultado.textContent = `Error: ${err.message}`;
        apiResultado.classList.add('error');
      }
    }
  });
}

async function eliminarAlumno(matricula) {
  if (!confirm(`¿Eliminar al alumno con matrícula ${matricula}?`)) return;

  try {
    const res = await fetch(`/api/alumnos/${encodeURIComponent(matricula)}`, {
      method: 'DELETE',
    });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    await cargarAlumnos();
    if (tablaEstado) tablaEstado.textContent = 'Alumno eliminado correctamente.';
  } catch (err) {
    console.error(err);
    if (tablaEstado) tablaEstado.textContent = `Error al eliminar: ${err.message}`;
  }
}

if (btnActualizar) {
  btnActualizar.addEventListener('click', cargarAlumnos);
}

if (tbody) {
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', cargarAlumnos);
  } else {
    cargarAlumnos();
  }
}