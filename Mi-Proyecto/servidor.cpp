#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>

using namespace std;

#define INVALID_SOCKET -1
#define CLOSE_SOCKET close

struct Alumno {
    string nombre;
    int edad;
    string matricula;
};

struct DatosAlumno {
    string nombre;
    int edad;
    string matricula;
    bool valido;
};

class Servidor {
private:
    int puerto;
    int socketServidor;
    string carpetaPublic;
    string archivoDatos;
    vector<Alumno> alumnos;

    int crearSocket();
    string leerPeticionCompleta(int cliente);
    void enviarRespuesta(int cliente, const string& respuesta);

    string extraerMetodo(const string& peticion) const;
    string extraerRuta(const string& peticion) const;
    string extraerCuerpo(const string& peticion) const;
    string normalizarRuta(string ruta) const;
    string obtenerMIME(const string& ruta) const;
    string construirRespuesta(int codigo, const string& mime, const string& cuerpo) const;

    string manejarAPI(const string& ruta, const string& metodo, const string& cuerpo);
    string servirArchivo(const string& ruta) const;

    bool cargarAlumnos();
    bool guardarAlumnos() const;
    string leerArchivo(const string& ruta) const;

    string escaparJSON(const string& s) const;
    string extraerValorJSON(const string& json, const string& clave) const;
    DatosAlumno parsearAlumno(const string& cuerpo) const;
    int buscarPorMatricula(const string& matricula) const;

public:
    Servidor(int p, string cp, string ad);
    ~Servidor();
    void ejecutar();
};

Servidor::Servidor(int p, string cp, string ad)
    : puerto(p), socketServidor(INVALID_SOCKET), carpetaPublic(cp), archivoDatos(ad) {
    cargarAlumnos();
}

Servidor::~Servidor() {
    if (socketServidor != INVALID_SOCKET) {
        CLOSE_SOCKET(socketServidor);
    }
}

int Servidor::crearSocket() {
    socketServidor = socket(AF_INET, SOCK_STREAM, 0);
    if (socketServidor == INVALID_SOCKET) return INVALID_SOCKET;

    int opt = 1;
    setsockopt(socketServidor, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in dir;
    memset(&dir, 0, sizeof(dir));
    dir.sin_family = AF_INET;
    dir.sin_addr.s_addr = INADDR_ANY;
    dir.sin_port = htons(puerto);

    if (bind(socketServidor, (sockaddr*)&dir, sizeof(dir)) != 0) return INVALID_SOCKET;
    if (listen(socketServidor, 10) != 0) return INVALID_SOCKET;

    return socketServidor;
}

string Servidor::leerPeticionCompleta(int cliente) {
    string peticion;
    char buffer[4096];

    while (peticion.find("\r\n\r\n") == string::npos) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) return peticion;
        peticion.append(buffer, n);
    }

    size_t posFin = peticion.find("\r\n\r\n");
    string cabeceras = peticion.substr(0, posFin);

    int contentLength = 0;
    size_t p = cabeceras.find("Content-Length:");
    if (p != string::npos) {
        size_t fin = cabeceras.find("\r\n", p);
        if (fin == string::npos) fin = cabeceras.size();
        string valor = cabeceras.substr(p + 15, fin - (p + 15));
        size_t i = valor.find_first_not_of(" \t");
        if (i != string::npos) valor = valor.substr(i);
        try { contentLength = stoi(valor); } catch (...) {}
    }

    size_t bodyInicio = posFin + 4;
    while (peticion.size() - bodyInicio < (size_t)contentLength) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) break;
        peticion.append(buffer, n);
    }

    return peticion;
}

void Servidor::enviarRespuesta(int cliente, const string& respuesta) {
    send(cliente, respuesta.c_str(), respuesta.length(), 0);
}

string Servidor::extraerMetodo(const string& peticion) const {
    size_t fin = peticion.find("\r\n");
    string primera = peticion.substr(0, fin);
    size_t p = primera.find(' ');
    return (p != string::npos) ? primera.substr(0, p) : "";
}

string Servidor::extraerRuta(const string& peticion) const {
    size_t fin = peticion.find("\r\n");
    string primera = peticion.substr(0, fin);
    size_t p1 = primera.find(' ');
    if (p1 == string::npos) return "/";
    size_t p2 = primera.find(' ', p1 + 1);
    if (p2 == string::npos) return "/";
    return primera.substr(p1 + 1, p2 - p1 - 1);
}

string Servidor::extraerCuerpo(const string& peticion) const {
    size_t pos = peticion.find("\r\n\r\n");
    return (pos != string::npos) ? peticion.substr(pos + 4) : "";
}

string Servidor::normalizarRuta(string ruta) const {
    size_t q = ruta.find('?');
    if (q != string::npos) ruta = ruta.substr(0, q);
    size_t h = ruta.find('#');
    if (h != string::npos) ruta = ruta.substr(0, h);
    if (ruta == "/" || ruta.empty()) ruta = "/index.html";
    return ruta;
}

string Servidor::obtenerMIME(const string& ruta) const {
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".html") return "text/html; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".css")  return "text/css; charset=utf-8";
    if (ruta.size() >= 3 && ruta.substr(ruta.size() - 3) == ".js")   return "application/javascript; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".png")  return "image/png";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".jpg")  return "image/jpeg";
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".jpeg") return "image/jpeg";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".gif")  return "image/gif";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".svg")  return "image/svg+xml";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".ico")  return "image/x-icon";
    return "text/plain; charset=utf-8";
}

string Servidor::construirRespuesta(int codigo, const string& mime, const string& cuerpo) const {
    string estado;
    switch (codigo) {
        case 200: estado = "200 OK"; break;
        case 201: estado = "201 Created"; break;
        case 204: estado = "204 No Content"; break;
        case 400: estado = "400 Bad Request"; break;
        case 404: estado = "404 Not Found"; break;
        case 405: estado = "405 Method Not Allowed"; break;
        case 409: estado = "409 Conflict"; break;
        case 415: estado = "415 Unsupported Media Type"; break;
        case 500: estado = "500 Internal Server Error"; break;
        default:  estado = "500 Internal Server Error";
    }

    return "HTTP/1.1 " + estado + "\r\n"
         + "Content-Type: " + mime + "\r\n"
         + "Content-Length: " + to_string(cuerpo.size()) + "\r\n"
         + "Access-Control-Allow-Origin: *\r\n"
         + "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
         + "Access-Control-Allow-Headers: Content-Type\r\n"
         + "Connection: close\r\n"
         + "\r\n"
         + cuerpo;
}

string Servidor::manejarAPI(const string& ruta, const string& metodo, const string& cuerpo) {
    if (metodo == "OPTIONS") {
        return construirRespuesta(204, "text/plain", "");
    }

    if (ruta == "/api/alumnos" && metodo == "GET") {
        string json = "[";
        for (size_t i = 0; i < alumnos.size(); i++) {
            const auto& a = alumnos[i];
            if (i > 0) json += ",";
            json += "{\"nombre\":\""    + escaparJSON(a.nombre)    + "\","
                  + "\"edad\":"         + to_string(a.edad)        + ","
                  + "\"matricula\":\""  + escaparJSON(a.matricula) + "\"}";
        }
        json += "]";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta == "/api/alumnos" && metodo == "POST") {
        DatosAlumno d = parsearAlumno(cuerpo);

        if (!d.valido) {
            return construirRespuesta(400, "application/json; charset=utf-8", "{\"error\":\"Datos inválidos\"}");
        }

        if (buscarPorMatricula(d.matricula) != -1) {
            return construirRespuesta(409, "application/json; charset=utf-8", "{\"error\":\"Matrícula duplicada\"}");
        }

        Alumno nuevo;
        nuevo.nombre = d.nombre;
        nuevo.edad = d.edad;
        nuevo.matricula = d.matricula;
        alumnos.push_back(nuevo);

        if (!guardarAlumnos()) {
            alumnos.pop_back();
            return construirRespuesta(500, "application/json; charset=utf-8", "{\"error\":\"Error al guardar\"}");
        }

        string json = "{\"nombre\":\""    + escaparJSON(nuevo.nombre)    + "\","
                    + "\"edad\":"         + to_string(nuevo.edad)        + ","
                    + "\"matricula\":\""  + escaparJSON(nuevo.matricula) + "\"}";
        return construirRespuesta(201, "application/json; charset=utf-8", json);
    }
    else if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "GET") {
        string matricula = ruta.substr(13);
        int idx = buscarPorMatricula(matricula);
        if (idx == -1) {
            return construirRespuesta(404, "application/json; charset=utf-8", "{\"error\":\"No encontrado\"}");
        }
        const auto& a = alumnos[idx];
        string json = "{\"nombre\":\""    + escaparJSON(a.nombre)    + "\","
                    + "\"edad\":"         + to_string(a.edad)        + ","
                    + "\"matricula\":\""  + escaparJSON(a.matricula) + "\"}";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "PUT") {
        string matricula = ruta.substr(13);
        int idx = buscarPorMatricula(matricula);

        if (idx == -1) {
            return construirRespuesta(404, "application/json; charset=utf-8", "{\"error\":\"Alumno no encontrado\"}");
        }

        DatosAlumno d = parsearAlumno(cuerpo);

        if (!d.valido) {
            return construirRespuesta(400, "application/json; charset=utf-8", "{\"error\":\"Datos inválidos\"}");
        }

        Alumno respaldo = alumnos[idx];
        alumnos[idx].nombre = d.nombre;
        alumnos[idx].edad   = d.edad;

        if (!guardarAlumnos()) {
            alumnos[idx] = respaldo;
            return construirRespuesta(500, "application/json; charset=utf-8", "{\"error\":\"Error al guardar\"}");
        }

        string json = "{\"nombre\":\""    + escaparJSON(alumnos[idx].nombre)    + "\","
                    + "\"edad\":"         + to_string(alumnos[idx].edad)         + ","
                    + "\"matricula\":\""  + escaparJSON(alumnos[idx].matricula) + "\"}";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "DELETE") {
        string matricula = ruta.substr(13);
        int idx = buscarPorMatricula(matricula);

        if (idx == -1) {
            return construirRespuesta(404, "application/json; charset=utf-8", "{\"error\":\"Alumno no encontrado\"}");
        }

        Alumno respaldo = alumnos[idx];
        alumnos.erase(alumnos.begin() + idx);

        if (!guardarAlumnos()) {
            alumnos.insert(alumnos.begin() + idx, respaldo);
            return construirRespuesta(500, "application/json; charset=utf-8", "{\"error\":\"Error al guardar\"}");
        }

        return construirRespuesta(200, "application/json; charset=utf-8", "{\"ok\":true}");
    }

    return construirRespuesta(405, "application/json; charset=utf-8", "{\"error\":\"Método no permitido\"}");
}

string Servidor::servirArchivo(const string& ruta) const {
    if (ruta.find("..") != string::npos) {
        return construirRespuesta(400, "text/plain; charset=utf-8", "Ruta no permitida");
    }

    string archivo = ruta.substr(1);
    string contenido = leerArchivo(carpetaPublic + archivo);

    if (contenido.empty() && carpetaPublic.empty()) {
        contenido = leerArchivo("Public/" + archivo);
    }

    if (contenido.empty()) {
        return construirRespuesta(404, "text/html; charset=utf-8", "<h1>404 - No encontrado</h1>");
    }

    string mime = obtenerMIME(archivo);
    return construirRespuesta(200, mime, contenido);
}

bool Servidor::cargarAlumnos() {
    alumnos.clear();
    ifstream archivo(archivoDatos);
    if (!archivo.is_open()) return true;

    string linea;
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        string nombre, edadStr, matricula;
        if (!getline(ss, nombre, '|')) continue;
        if (!getline(ss, edadStr, '|')) continue;
        if (!getline(ss, matricula)) continue;

        Alumno a;
        a.nombre = nombre;
        a.edad = atoi(edadStr.c_str());
        a.matricula = matricula;
        alumnos.push_back(a);
    }
    archivo.close();
    return true;
}

bool Servidor::guardarAlumnos() const {
    ofstream archivo(archivoDatos);
    if (!archivo.is_open()) return false;

    for (const auto& a : alumnos) {
        archivo << a.nombre << "|" << a.edad << "|" << a.matricula << "\n";
    }
    archivo.close();
    return !archivo.fail();
}

string Servidor::leerArchivo(const string& ruta) const {
    ifstream archivo(ruta, ios::binary);
    if (!archivo.is_open()) return "";
    ostringstream ss;
    ss << archivo.rdbuf();
    return ss.str();
}

string Servidor::escaparJSON(const string& s) const {
    string r;
    for (char c : s) {
        switch (c) {
            case '"':  r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n";  break;
            case '\r': r += "\\r";  break;
            case '\t': r += "\\t";  break;
            default:   r += c;
        }
    }
    return r;
}

string Servidor::extraerValorJSON(const string& json, const string& clave) const {
    string patron = "\"" + clave + "\"";
    size_t pos = json.find(patron);
    if (pos == string::npos) return "";

    size_t dosPuntos = json.find(':', pos + patron.length());
    if (dosPuntos == string::npos) return "";

    size_t i = dosPuntos + 1;
    while (i < json.length() && (json[i] == ' ' || json[i] == '\t')) i++;

    if (i >= json.length()) return "";

    if (json[i] == '"') {
        i++;
        string valor;
        while (i < json.length() && json[i] != '"') {
            if (json[i] == '\\' && i + 1 < json.length()) {
                i++;
                switch (json[i]) {
                    case 'n': valor += '\n'; break;
                    case 't': valor += '\t'; break;
                    case 'r': valor += '\r'; break;
                    case '"': valor += '"';  break;
                    case '\\': valor += '\\'; break;
                    default: valor += json[i];
                }
            } else {
                valor += json[i];
            }
            i++;
        }
        return valor;
    } else {
        string valor;
        while (i < json.length() && json[i] != ',' && json[i] != '}' && json[i] != ' ') {
            valor += json[i];
            i++;
        }
        return valor;
    }
}

DatosAlumno Servidor::parsearAlumno(const string& cuerpo) const {
    DatosAlumno d;
    d.valido = false;
    d.edad = 0;

    d.nombre = extraerValorJSON(cuerpo, "nombre");
    d.matricula = extraerValorJSON(cuerpo, "matricula");
    string edadStr = extraerValorJSON(cuerpo, "edad");

    if (d.nombre.empty() || d.matricula.empty() || edadStr.empty()) return d;

    for (char c : edadStr) {
        if (!isdigit(c)) return d;
    }

    d.edad = atoi(edadStr.c_str());
    if (d.edad <= 0) return d;

    d.valido = true;
    return d;
}

int Servidor::buscarPorMatricula(const string& matricula) const {
    for (size_t i = 0; i < alumnos.size(); i++) {
        if (alumnos[i].matricula == matricula) return (int)i;
    }
    return -1;
}

void Servidor::ejecutar() {
    if (crearSocket() == INVALID_SOCKET) {
        cerr << "No se pudo iniciar el servidor\n";
        return;
    }
    cout << "Servidor escuchando en http://localhost:" << puerto << "\n";

    while (true) {
        sockaddr_in clienteDir;
        socklen_t tam = sizeof(clienteDir);
        int cliente = accept(socketServidor, (sockaddr*)&clienteDir, &tam);
        if (cliente == INVALID_SOCKET) continue;

        string peticion = leerPeticionCompleta(cliente);
        if (peticion.empty()) {
            CLOSE_SOCKET(cliente);
            continue;
        }

        string metodo = extraerMetodo(peticion);
        string ruta   = normalizarRuta(extraerRuta(peticion));
        string cuerpo = extraerCuerpo(peticion);

        cout << "[REQ] " << metodo << " " << ruta << "\n";

        string respuesta;
        if (ruta.rfind("/api/", 0) == 0) {
            respuesta = manejarAPI(ruta, metodo, cuerpo);
        } else {
            respuesta = servirArchivo(ruta);
        }

        enviarRespuesta(cliente, respuesta);
        CLOSE_SOCKET(cliente);
    }
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    Servidor servidor(8080, "", "usuarios.txt");
    servidor.ejecutar();
    return 0;
}