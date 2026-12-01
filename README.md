# 🎓 Sistema CRUD Orientado a Objetos - C++ & Web

¡Bienvenido al sistema de administración de alumnos! Este proyecto implementa un **CRUD completo** (Create, Read, Update, Delete) con un frontend en **HTML, CSS y JavaScript**, y un backend en **C++**.

Este repositorio corresponde a la **Actividad 33: Del código procedural a la POO**, donde el servidor ha sido refactorizado para utilizar **Programación Orientada a Objetos**, encapsulando el estado y el comportamiento en una clase `Servidor`.

---

## 🚀 Características Principales

* **Arquitectura Orientada a Objetos:** El servidor ahora es un objeto instanciable con estado propio.
* **Backend en C++:** Servidor HTTP ligero construido desde cero usando sockets POSIX.
* **API RESTful:** Rutas limpias para manejar los recursos (`/api/alumnos`).
* **Persistencia:** Todos los cambios se guardan automáticamente en `usuarios.txt`.
* **Frontend Dinámico:** Interfaz interactiva con fondo animado y comunicación asíncrona mediante `fetch()`.

---

## 🏗️ Evolución de la Arquitectura (Procedural vs. POO)

### Antes (Procedural - Actividad 32)
El estado vivía en variables globales y las funciones operaban sobre ellos.
```cpp
vector<Alumno> alumnos;
void procesarPOST(const string& cuerpo, int cliente);
