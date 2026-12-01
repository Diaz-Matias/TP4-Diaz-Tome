#include <cstddef>
#include <fstream>
#include <iostream>
#include <ostream>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "graphClass.h"

//cosas q necesito - mati
#include <algorithm>// sort
#include <stack>// DFS
#include <unordered_set> // visitados

using namespace std;

// Vértices: nombre de la ciudad, con su provincia como dato.
// Aristas: distancia aproximada en km. Cada ruta está en los dos sentidos.
using GrafoCiudades = Graph<string, int>;

// ================================================================
//                     CARGA DEL GRAFO (ya dada)
// ================================================================

static string strip(const string& s) {
    const char* ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

static vector<string> split(const string& l) {
    vector<string> campos;
    stringstream ss(l);
    string campo;
    while (getline(ss, campo, ',')) campos.push_back(strip(campo));
    return campos;
}

static bool cargarCiudades(GrafoCiudades& g, const string& path) {
    ifstream file(path);
    if (!file) {
        cerr << "No se pudo abrir el archivo: " << path << "\n";
        return false;
    }
    string l;
    getline(file, l);  // encabezado: ciudad,provincia,lat,lon
    while (getline(file, l)) {
        l = strip(l);
        if (l.empty()) continue;
        vector<string> c = split(l);
        g.add_vertex(c[0], c[1]);
    }
    return true;
}

static bool cargarRutas(GrafoCiudades& g, const string& path) {
    ifstream file(path);
    if (!file) {
        cerr << "No se pudo abrir el archivo: " << path << "\n";
        return false;
    }
    string l;
    getline(file, l);  // encabezado: ciudad1,ciudad2,distancia_km
    while (getline(file, l)) {
        l = strip(l);
        if (l.empty()) continue;
        vector<string> c = split(l);
        int distancia = stoi(c[2]);
        g.add_edge(c[0], c[1], distancia);
        g.add_edge(c[1], c[0], distancia);
    }
    return true;
}

// Posición de la ciudad en g.get_vertices() (-1 si no está).
int indiceDe(const GrafoCiudades& g, const string& ciudad) {
    vector<string> ciudades = g.get_vertices();
    for (int i = 0; i < (int)ciudades.size(); i++) {
        if (ciudades[i] == ciudad) return i;
    }
    return -1;
}

// ================================================================
//                  EJERCICIO 1: COMPONENTES CONEXAS
// ================================================================

void bfsComponente(const GrafoCiudades& g,const string& inicio, unordered_set<string>& visitado ,vector<string>& componente) {
    queue<string> q;
    q.push(inicio);
    while (!q.empty()) {
        string x = q.front();
        q.pop();
        if (visitado.count(x) == 0) {
            visitado.insert(x);
            componente.push_back(x);
            for (const string& y : g.get_neighbors(x)) {
                if (visitado.count(y) == 0) q.push(y);
            }
        }
    }
}
vector<vector<string>> componentesConexas(const GrafoCiudades& g) {
    unordered_set<string> visitado;
    vector<vector<string>> componentes;

    for (const string& v:g.get_vertices()) {
        if (visitado.count(v) == 0) {
            vector<string> componente;
            bfsComponente(g,v,visitado,componente);
            componentes.push_back(componente);
        }
        
    }
    return componentes;
}

// ================================================================
//        EJERCICIO 2: CAMINO MÍNIMO CON PESOS DE TODOS CON TODOS
// ================================================================

const int INFINITO = 1000000000;

// dist[i][j]: distancia mínima en km entre la ciudad i y la ciudad j, con
// las ciudades numeradas en el orden de g.get_vertices() (INFINITO si no hay
// camino).
vector<vector<int>> distanciasTodosConTodos(const GrafoCiudades& g) {
    vector<string> vertices = g.get_vertices();
    vector<vector<int>> dist(vertices.size(), vector<int>(vertices.size(), INFINITO));
    for (size_t i = 0; i < vertices.size(); i++) {
        dist[i][i] = 0;
        for (const string& vecino:g.get_neighbors(vertices[i])) {
            int j = indiceDe(g, vecino);
            dist[i][j] = g.get_edge_data(vertices[i], vecino).value();
        }
    }
    for (size_t k=0;k<vertices.size();k++) {
        for (size_t i = 0; i < vertices.size(); i++) {
            if (dist[i][k]==INFINITO) continue;
            for (size_t j=0; j<vertices.size();j++) {
                if (dist[k][j]==INFINITO) continue;
                if (dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                }
            }
        }
    }
    return dist;
}

// ================================================================
//                     EJERCICIO 3: TRIÁNGULOS
// ================================================================

int contarTriangulos(const GrafoCiudades& g) {
    int cantidad_triangulos = 0;
    for (const string& v : g.get_vertices()){
        vector<string> vecinos = g.get_neighbors(v);
        for (size_t i = 0 ; i < vecinos.size() ; i++){
            for (size_t j = i+1 ; j < vecinos.size() ; j++){
                if (g.edge_exists(vecinos[i], vecinos[j])){
                    cantidad_triangulos++;
                }
            }
        }
    }
    return cantidad_triangulos / 3;
}

// ================================================================
//                EJERCICIO 4: DIÁMETRO CON PESOS
// ================================================================

class Diametro {
public:
    int distancia;
    string ciudad1;
    string ciudad2;
};

Diametro diametro(const GrafoCiudades& g, const vector<vector<int>>& dist) {
    vector<string> vertices = g.get_vertices();
    Diametro d={0, "", ""};
    for (size_t i=0;i<vertices.size();i++) {
        for (size_t j=i+1;j<vertices.size();j++) {
            if (dist[i][j]==INFINITO) continue;
            if (dist[i][j]> d.distancia) {
                d ={dist[i][j],vertices[i], vertices[j]};
            }
        }
    }
    return d;
}

// ================================================================
//          EJERCICIO 5: RANDOM WALKS Y LA CIUDAD MÁS CENTRAL
// ================================================================

// visitas[c]: cantidad de veces que los random walks pasaron por c.
using Visitas = unordered_map<string, int>;

Visitas randomWalks(const GrafoCiudades& g, int cantidad, int largo) {
    Visitas visitas;
    vector<string> ciudades = g.get_vertices();
    mt19937 gen(42);

    for (int i = 0; i < cantidad; i++) {
        string actual = ciudades[gen() % ciudades.size()];
        visitas[actual]++;

        for (int paso = 0; paso < largo; paso++) {
            vector<string> vecinos = g.get_neighbors(actual);
            if (vecinos.size() == 0) {
                break;
            }
            actual = vecinos[gen() % vecinos.size()];
            visitas[actual]++;
        }
    }
    return visitas;
}

Visitas randomWalksPorDistancia(const GrafoCiudades& g, int cantidad, int largo) {
    Visitas visitas;
    vector<string> ciudades = g.get_vertices();
    mt19937 gen(42);

    for (int i = 0; i < cantidad; i++) {
        string actual = ciudades[gen() % ciudades.size()];
        visitas[actual]++;

        for (int paso = 0; paso < largo; paso++) {
            vector<string> vecinos = g.get_neighbors(actual);
            if (vecinos.size() == 0) {
                break;
            }
            vector<int> boletos;
            int total = 0;
            for (const string& v : vecinos) {
                int km = *g.get_edge_data(actual, v);
                boletos.push_back(1000000 / km);
                total += 1000000 / km;
            }
            int sorteo = static_cast<int>(gen() % total);
            size_t toco = 0;
            while (sorteo >= boletos[toco]) {
                sorteo -= boletos[toco];
                toco++;
            }
            actual = vecinos[toco];
            visitas[actual]++;
        }
    }
    return visitas;
}

void TOP_10_Ciudades(Visitas v){
        for(int i = 0 ; i < 10 ; i++){
            string mejor= "";
            int MaxVisitas = -1;
            for (const auto& par: v){
                if (par.second > MaxVisitas || (par.second == MaxVisitas && par.first < mejor)){
                    mejor = par.first;
                    MaxVisitas = par.second;
                }
            }
            cout << i + 1 << ". " << mejor << ": " << MaxVisitas << "\n";
            v.erase(mejor);
        }
    }

// ================================================================
//                   EJERCICIO 6: ANÁLISIS LIBRE
// ================================================================

void analisisLibre(const GrafoCiudades& g, const vector<vector<int>>& dist) {
    vector<string> vertices = g.get_vertices();
    size_t n = vertices.size();
    vector<pair<double, string>> closenes;
    for (size_t i = 0; i < n; i++) {
        long long suma = 0;
        int cantidad = 0;
        for (size_t j = 0; j < n; j++) {
            if (j == i or dist[i][j] == INFINITO) continue;
            suma += dist[i][j];
            cantidad++;
        }
        double c = 0.0;
        if (cantidad > 0) {
            c = (double)cantidad / (double)suma;  
            c *= (double)cantidad / (double)(n - 1);
        }
        closenes.push_back({c, vertices[i]});
    }

    sort(closenes.begin(), closenes.end(), greater<pair<double, string>>());

    cout << "Top 10 por closeness centrality:\n";
    for (size_t i = 0; i < 10 && i < closenes.size(); i++) {
        cout << i + 1 << ". " << closenes[i].second<< " (" << closenes[i].first << ")\n";
    }
}

// ================================================================
//                              MAIN
// ================================================================

int main(int argc, char* argv[]) {
    string pathCiudades = argc > 1 ? argv[1] : "ciudades_argentina.csv";
    string pathRutas = argc > 2 ? argv[2] : "grafo_ciudades.csv";

    GrafoCiudades g;
    if (!cargarCiudades(g, pathCiudades)) return 1;
    if (!cargarRutas(g, pathRutas)) return 1;
    cout << "Ciudades cargadas: " << g.get_vertices().size() << "\n\n";

    cout << "=== Ejercicio 1 ===\n";
    vector<vector<string>> componentes = componentesConexas(g);
    cout << "Componentes conexas: " << componentes.size() << "\n";
    // TODO: tamaño de la más grande y ciudades que quedan fuera de ella
    size_t iMax = 0;
    for (size_t i = 0; i < componentes.size(); i++) {
        if (componentes[i].size() > componentes[iMax].size()) iMax = i;
    }
    cout << "Tamaño de la componente más grande: " << componentes[iMax].size() << "\n";
    cout << "Ciudades que quedaron fuera: \n";
    for (size_t i = 0; i<componentes.size();i++){
        if (i!=iMax){
            for (string j:componentes[i]){
                cout <<j<<"\n";
            }
        }
    }



    cout << "\n=== Ejercicio 2 ===\n";
    vector<vector<int>> dist = distanciasTodosConTodos(g);
    //distancias Buenos Aires - La Quiaca y Buenos Aires - Ushuaia
    int ba=indiceDe(g,"Buenos Aires");
    int lq=indiceDe(g,"La Quiaca");
    int us=indiceDe(g,"Ushuaia");
    if (dist[ba][lq] != INFINITO){
        cout<<"Buenos Aires-La Quiaca: "<<dist[ba][lq]<<" km\n";
    }
    else{
        cout << "Buenos Aires-La Quiaca: no hay camino\n";
    }
    if (dist[ba][us] == INFINITO){
        cout << "Buenos Aires-Ushuaia: no hay camino\n";
    }
    else{
        cout << "Buenos Aires-Ushuaia: " << dist[ba][us] << " km\n";
    }

    cout << "\n=== Ejercicio 3 ===\n";
    cout << "Triángulos: " << contarTriangulos(g) << "\n";

    cout << "\n=== Ejercicio 4 ===\n";
    Diametro d = diametro(g, dist);
    cout << "Diámetro: " << d.distancia << " km, entre " << d.ciudad1 << " y "
              << d.ciudad2 << "\n";

    cout << "\n=== Ejercicio 5 ===\n";
    Visitas visitas = randomWalks(g, 10000, 100);
    Visitas visitasPorDistancia = randomWalksPorDistancia(g, 10000, 100);
    // TODO: las 10 ciudades más visitadas en cada caso, y las 10 de mayor grado
    Visitas grado;
    for (const string& c : g.get_vertices()) {
        grado[c] = static_cast<int>(g.get_neighbors(c).size());
    }
    cout << "Top 10 random walks:\n";
    TOP_10_Ciudades(visitas);
    cout << "\nTop 10 random walks por distancia:\n";
    TOP_10_Ciudades(visitasPorDistancia);
    cout << "\nTop 10 por grado:\n";
    TOP_10_Ciudades(grado);

    cout << "\n=== Ejercicio 6 ===\n";
    analisisLibre(g, dist);

    return 0;
}
