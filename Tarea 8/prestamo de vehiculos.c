/*
 * Programa de prestamos para compra de vehiculos
 * - Listas enlazadas + memoria dinamica (malloc/free)
 * - Datos guardados en archivos JSON (un objeto por linea)
 *
 * Compilar:  gcc prestamos_vehiculos.c -o prestamos
 * Ejecutar:  ./prestamos
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- ESTRUCTURAS (cada una es un nodo de lista enlazada) ---------- */

typedef struct Vehiculo {
    int id;
    char marca[50];
    char modelo[50];
    int anio;
    double precio;
    struct Vehiculo *sig;
} Vehiculo;

typedef struct Cliente {
    char cedula[20];
    char nombre[60];
    struct Cliente *sig;
} Cliente;

typedef struct Prestamo {
    int id;
    char cedula[20];
    int idVehiculo;
    double total;      /* lo que se debe pagar en total (con interes) */
    int plazo;         /* meses */
    double cuota;      /* pago mensual */
    double saldo;      /* lo que falta por pagar */
    char *pagados;     /* arreglo dinamico: '1' = pagado, '0' = no pagado */
    struct Prestamo *sig;
} Prestamo;

typedef struct Abono {
    int idPrestamo;
    double monto;
    struct Abono *sig;
} Abono;

/* cabezas de las listas */
Vehiculo *vehiculos = NULL;
Cliente  *clientes  = NULL;
Prestamo *prestamos = NULL;
Abono    *abonos    = NULL;

/* ---------- UTILIDADES ---------- */

void leerTexto(const char *msg, char *dest, int tam) {
    printf("%s", msg);
    fgets(dest, tam, stdin);
    dest[strcspn(dest, "\n")] = '\0';
}

int leerInt(const char *msg) {
    char buf[50];
    printf("%s", msg);
    fgets(buf, sizeof(buf), stdin);
    return atoi(buf);
}

double leerDouble(const char *msg) {
    char buf[50];
    printf("%s", msg);
    fgets(buf, sizeof(buf), stdin);
    return atof(buf);
}

/* ---------- BUSCAR ---------- */

Vehiculo *buscarVehiculo(int id) {
    for (Vehiculo *v = vehiculos; v; v = v->sig)
        if (v->id == id) return v;
    return NULL;
}

Cliente *buscarCliente(const char *cedula) {
    for (Cliente *c = clientes; c; c = c->sig)
        if (strcmp(c->cedula, cedula) == 0) return c;
    return NULL;
}

Prestamo *buscarPrestamo(int id) {
    for (Prestamo *p = prestamos; p; p = p->sig)
        if (p->id == id) return p;
    return NULL;
}

/* ---------- GUARDAR EN JSON ---------- */

void guardarVehiculos() {
    FILE *f = fopen("vehiculos.json", "w");
    if (!f) return;
    fprintf(f, "[\n");
    for (Vehiculo *v = vehiculos; v; v = v->sig) {
        fprintf(f, "{\"id\":%d,\"marca\":\"%s\",\"modelo\":\"%s\",\"anio\":%d,\"precio\":%.2f}%s\n",
                v->id, v->marca, v->modelo, v->anio, v->precio, v->sig ? "," : "");
    }
    fprintf(f, "]\n");
    fclose(f);
}

void guardarClientes() {
    FILE *f = fopen("clientes.json", "w");
    if (!f) return;
    fprintf(f, "[\n");
    for (Cliente *c = clientes; c; c = c->sig) {
        fprintf(f, "{\"cedula\":\"%s\",\"nombre\":\"%s\"}%s\n",
                c->cedula, c->nombre, c->sig ? "," : "");
    }
    fprintf(f, "]\n");
    fclose(f);
}

void guardarPrestamos() {
    FILE *f = fopen("prestamos.json", "w");
    if (!f) return;
    fprintf(f, "[\n");
    for (Prestamo *p = prestamos; p; p = p->sig) {
        fprintf(f, "{\"id\":%d,\"cedula\":\"%s\",\"idVehiculo\":%d,\"total\":%.2f,\"plazo\":%d,\"cuota\":%.2f,\"saldo\":%.2f,\"pagados\":\"%.*s\"}%s\n",
                p->id, p->cedula, p->idVehiculo, p->total, p->plazo, p->cuota, p->saldo,
                p->plazo, p->pagados, p->sig ? "," : "");
    }
    fprintf(f, "]\n");
    fclose(f);
}

void guardarAbonos() {
    FILE *f = fopen("abonos.json", "w");
    if (!f) return;
    fprintf(f, "[\n");
    for (Abono *a = abonos; a; a = a->sig) {
        fprintf(f, "{\"idPrestamo\":%d,\"monto\":%.2f}%s\n",
                a->idPrestamo, a->monto, a->sig ? "," : "");
    }
    fprintf(f, "]\n");
    fclose(f);
}

void guardarTodo() {
    guardarVehiculos();
    guardarClientes();
    guardarPrestamos();
    guardarAbonos();
}

/* ---------- INSERTAR AL FINAL DE CADA LISTA ---------- */

void agregarVehiculoLista(Vehiculo *nuevo) {
    nuevo->sig = NULL;
    if (!vehiculos) { vehiculos = nuevo; return; }
    Vehiculo *aux = vehiculos;
    while (aux->sig) aux = aux->sig;
    aux->sig = nuevo;
}

void agregarClienteLista(Cliente *nuevo) {
    nuevo->sig = NULL;
    if (!clientes) { clientes = nuevo; return; }
    Cliente *aux = clientes;
    while (aux->sig) aux = aux->sig;
    aux->sig = nuevo;
}

void agregarPrestamoLista(Prestamo *nuevo) {
    nuevo->sig = NULL;
    if (!prestamos) { prestamos = nuevo; return; }
    Prestamo *aux = prestamos;
    while (aux->sig) aux = aux->sig;
    aux->sig = nuevo;
}

void agregarAbonoLista(Abono *nuevo) {
    nuevo->sig = NULL;
    if (!abonos) { abonos = nuevo; return; }
    Abono *aux = abonos;
    while (aux->sig) aux = aux->sig;
    aux->sig = nuevo;
}

/* ---------- CARGAR DESDE JSON ---------- */

void cargarVehiculos() {
    FILE *f = fopen("vehiculos.json", "r");
    if (!f) return;
    char linea[300];
    while (fgets(linea, sizeof(linea), f)) {
        char *p = strchr(linea, '{');
        if (!p) continue;
        Vehiculo *v = malloc(sizeof(Vehiculo));
        if (sscanf(p, "{\"id\":%d,\"marca\":\"%49[^\"]\",\"modelo\":\"%49[^\"]\",\"anio\":%d,\"precio\":%lf",
                   &v->id, v->marca, v->modelo, &v->anio, &v->precio) == 5)
            agregarVehiculoLista(v);
        else
            free(v);
    }
    fclose(f);
}

void cargarClientes() {
    FILE *f = fopen("clientes.json", "r");
    if (!f) return;
    char linea[300];
    while (fgets(linea, sizeof(linea), f)) {
        char *p = strchr(linea, '{');
        if (!p) continue;
        Cliente *c = malloc(sizeof(Cliente));
        if (sscanf(p, "{\"cedula\":\"%19[^\"]\",\"nombre\":\"%59[^\"]\"", c->cedula, c->nombre) == 2)
            agregarClienteLista(c);
        else
            free(c);
    }
    fclose(f);
}

void cargarPrestamos() {
    FILE *f = fopen("prestamos.json", "r");
    if (!f) return;
    char linea[500];
    while (fgets(linea, sizeof(linea), f)) {
        char *p = strchr(linea, '{');
        if (!p) continue;
        Prestamo *pr = malloc(sizeof(Prestamo));
        char pag[200];
        if (sscanf(p, "{\"id\":%d,\"cedula\":\"%19[^\"]\",\"idVehiculo\":%d,\"total\":%lf,\"plazo\":%d,\"cuota\":%lf,\"saldo\":%lf,\"pagados\":\"%199[^\"]\"",
                   &pr->id, pr->cedula, &pr->idVehiculo, &pr->total, &pr->plazo,
                   &pr->cuota, &pr->saldo, pag) == 8) {
            pr->pagados = malloc(pr->plazo);       /* memoria dinamica */
            for (int i = 0; i < pr->plazo; i++)
                pr->pagados[i] = (i < (int)strlen(pag)) ? pag[i] : '0';
            agregarPrestamoLista(pr);
        } else {
            free(pr);
        }
    }
    fclose(f);
}

void cargarAbonos() {
    FILE *f = fopen("abonos.json", "r");
    if (!f) return;
    char linea[200];
    while (fgets(linea, sizeof(linea), f)) {
        char *p = strchr(linea, '{');
        if (!p) continue;
        Abono *a = malloc(sizeof(Abono));
        if (sscanf(p, "{\"idPrestamo\":%d,\"monto\":%lf", &a->idPrestamo, &a->monto) == 2)
            agregarAbonoLista(a);
        else
            free(a);
    }
    fclose(f);
}

/* ---------- GESTION DE VEHICULOS ---------- */

void agregarVehiculo() {
    Vehiculo *v = malloc(sizeof(Vehiculo));
    v->id = leerInt("ID del vehiculo: ");
    if (buscarVehiculo(v->id)) {
        printf("Ya existe un vehiculo con ese ID.\n");
        free(v);
        return;
    }
    leerTexto("Marca: ", v->marca, sizeof(v->marca));
    leerTexto("Modelo: ", v->modelo, sizeof(v->modelo));
    v->anio = leerInt("Anio: ");
    v->precio = leerDouble("Precio: ");
    agregarVehiculoLista(v);
    guardarVehiculos();
    printf("Vehiculo agregado.\n");
}

void listarVehiculos() {
    if (!vehiculos) { printf("No hay vehiculos.\n"); return; }
    printf("\n%-5s %-15s %-15s %-6s %s\n", "ID", "MARCA", "MODELO", "ANIO", "PRECIO");
    for (Vehiculo *v = vehiculos; v; v = v->sig)
        printf("%-5d %-15s %-15s %-6d %.2f\n", v->id, v->marca, v->modelo, v->anio, v->precio);
}

/* ---------- GESTION DE CLIENTES ---------- */

void agregarCliente() {
    Cliente *c = malloc(sizeof(Cliente));
    leerTexto("Cedula: ", c->cedula, sizeof(c->cedula));
    if (buscarCliente(c->cedula)) {
        printf("Ya existe un cliente con esa cedula.\n");
        free(c);
        return;
    }
    leerTexto("Nombre: ", c->nombre, sizeof(c->nombre));
    agregarClienteLista(c);
    guardarClientes();
    printf("Cliente agregado.\n");
}

void buscarClienteMenu() {
    char ced[20];
    leerTexto("Cedula a buscar: ", ced, sizeof(ced));
    Cliente *c = buscarCliente(ced);
    if (c) printf("Encontrado -> %s (%s)\n", c->nombre, c->cedula);
    else   printf("No se encontro ese cliente.\n");
}

void borrarCliente() {
    char ced[20];
    leerTexto("Cedula del cliente a borrar: ", ced, sizeof(ced));

    /* no dejo borrar si tiene prestamos, para no dejar datos huerfanos */
    for (Prestamo *p = prestamos; p; p = p->sig)
        if (strcmp(p->cedula, ced) == 0) {
            printf("Ese cliente tiene prestamos, no se puede borrar.\n");
            return;
        }

    Cliente *actual = clientes, *anterior = NULL;
    while (actual && strcmp(actual->cedula, ced) != 0) {
        anterior = actual;
        actual = actual->sig;
    }
    if (!actual) { printf("No se encontro ese cliente.\n"); return; }

    if (anterior) anterior->sig = actual->sig;
    else          clientes = actual->sig;
    free(actual);
    guardarClientes();
    printf("Cliente borrado.\n");
}

void listarClientes() {
    if (!clientes) { printf("No hay clientes.\n"); return; }
    printf("\n%-15s %s\n", "CEDULA", "NOMBRE");
    for (Cliente *c = clientes; c; c = c->sig)
        printf("%-15s %s\n", c->cedula, c->nombre);
}

/* ---------- PRESTAMOS ---------- */

void crearPrestamo() {
    char ced[20];
    leerTexto("Cedula del cliente: ", ced, sizeof(ced));
    if (!buscarCliente(ced)) { printf("Ese cliente no existe.\n"); return; }

    int idV = leerInt("ID del vehiculo: ");
    Vehiculo *v = buscarVehiculo(idV);
    if (!v) { printf("Ese vehiculo no existe.\n"); return; }

    Prestamo *p = malloc(sizeof(Prestamo));
    p->id = leerInt("ID del prestamo: ");
    if (buscarPrestamo(p->id)) {
        printf("Ya existe un prestamo con ese ID.\n");
        free(p);
        return;
    }

    double inicial = leerDouble("Inicial (lo que da de entrada): ");
    double tasa = leerDouble("Tasa de interes anual (%): ");
    p->plazo = leerInt("Plazo en meses: ");
    if (p->plazo <= 0) { printf("Plazo invalido.\n"); free(p); return; }

    double monto = v->precio - inicial;
    /* interes simple: monto * (1 + tasa/100 * anios) */
    p->total = monto * (1 + (tasa / 100.0) * (p->plazo / 12.0));
    p->cuota = p->total / p->plazo;
    p->saldo = p->total;
    strcpy(p->cedula, ced);
    p->idVehiculo = idV;

    p->pagados = malloc(p->plazo);                 /* memoria dinamica */
    for (int i = 0; i < p->plazo; i++) p->pagados[i] = '0';

    agregarPrestamoLista(p);
    guardarPrestamos();
    printf("Prestamo creado. Total a pagar: %.2f | Cuota mensual: %.2f\n", p->total, p->cuota);
}

void agregarAbono() {
    int id = leerInt("ID del prestamo: ");
    Prestamo *p = buscarPrestamo(id);
    if (!p) { printf("Prestamo no encontrado.\n"); return; }

    double monto = leerDouble("Monto del abono: ");
    if (monto <= 0 || monto > p->saldo) {
        printf("Monto invalido (el saldo actual es %.2f).\n", p->saldo);
        return;
    }

    Abono *a = malloc(sizeof(Abono));
    a->idPrestamo = id;
    a->monto = monto;
    agregarAbonoLista(a);

    p->saldo -= monto;
    guardarAbonos();
    guardarPrestamos();
    printf("Abono registrado. Nuevo saldo: %.2f\n", p->saldo);
}

void pagarMensualidad() {
    int id = leerInt("ID del prestamo: ");
    Prestamo *p = buscarPrestamo(id);
    if (!p) { printf("Prestamo no encontrado.\n"); return; }

    /* busco el primer mes sin pagar */
    int mes = -1;
    for (int i = 0; i < p->plazo; i++)
        if (p->pagados[i] == '0') { mes = i; break; }
    if (mes == -1) { printf("Este prestamo ya esta pagado completo.\n"); return; }

    double pago = (p->saldo < p->cuota) ? p->saldo : p->cuota;
    p->pagados[mes] = '1';
    p->saldo -= pago;
    if (p->saldo < 0.005) p->saldo = 0;

    guardarPrestamos();
    printf("Mes %d pagado (%.2f). Saldo restante: %.2f\n", mes + 1, pago, p->saldo);
}

void reporteEstado() {
    int id = leerInt("ID del prestamo: ");
    Prestamo *p = buscarPrestamo(id);
    if (!p) { printf("Prestamo no encontrado.\n"); return; }

    Cliente *c = buscarCliente(p->cedula);
    Vehiculo *v = buscarVehiculo(p->idVehiculo);

    printf("\n===== REPORTE DE ESTADO DE PAGO =====\n");
    printf("Cliente : %s (%s)\n", c ? c->nombre : "?", p->cedula);
    if (v) printf("Vehiculo: %s %s %d\n", v->marca, v->modelo, v->anio);
    printf("Total: %.2f | Cuota mensual: %.2f\n\n", p->total, p->cuota);

    printf("%-6s %s\n", "MES", "ESTADO");
    for (int i = 0; i < p->plazo; i++)
        printf("%-6d %s\n", i + 1, p->pagados[i] == '1' ? "PAGADO" : "NO PAGADO");

    printf("\nAbonos hechos:\n");
    int hay = 0;
    for (Abono *a = abonos; a; a = a->sig)
        if (a->idPrestamo == id) { printf("  - %.2f\n", a->monto); hay = 1; }
    if (!hay) printf("  (ninguno)\n");

    printf("\nSALDO PENDIENTE: %.2f\n", p->saldo);
}

/* ---------- LIBERAR MEMORIA AL SALIR ---------- */

void liberarTodo() {
    while (vehiculos) { Vehiculo *t = vehiculos; vehiculos = vehiculos->sig; free(t); }
    while (clientes)  { Cliente  *t = clientes;  clientes  = clientes->sig;  free(t); }
    while (abonos)    { Abono    *t = abonos;    abonos    = abonos->sig;    free(t); }
    while (prestamos) {
        Prestamo *t = prestamos;
        prestamos = prestamos->sig;
        free(t->pagados);
        free(t);
    }
}

/* ---------- MENUS ---------- */

void menuVehiculos() {
    int op;
    do {
        printf("\n--- VEHICULOS ---\n1. Agregar\n2. Listar\n0. Volver\n");
        op = leerInt("Opcion: ");
        if (op == 1) agregarVehiculo();
        else if (op == 2) listarVehiculos();
    } while (op != 0);
}

void menuClientes() {
    int op;
    do {
        printf("\n--- CLIENTES ---\n1. Agregar\n2. Buscar\n3. Borrar\n4. Listar\n0. Volver\n");
        op = leerInt("Opcion: ");
        if (op == 1) agregarCliente();
        else if (op == 2) buscarClienteMenu();
        else if (op == 3) borrarCliente();
        else if (op == 4) listarClientes();
    } while (op != 0);
}

void menuPrestamos() {
    int op;
    do {
        printf("\n--- PRESTAMOS ---\n1. Crear prestamo\n2. Agregar abono\n3. Pagar mensualidad\n4. Reporte de estado de pago\n0. Volver\n");
        op = leerInt("Opcion: ");
        if (op == 1) crearPrestamo();
        else if (op == 2) agregarAbono();
        else if (op == 3) pagarMensualidad();
        else if (op == 4) reporteEstado();
    } while (op != 0);
}

int main() {
    cargarVehiculos();
    cargarClientes();
    cargarPrestamos();
    cargarAbonos();

    int op;
    do {
        printf("\n===== PRESTAMOS DE VEHICULOS =====\n");
        printf("1. Vehiculos\n2. Clientes\n3. Prestamos\n0. Salir\n");
        op = leerInt("Opcion: ");
        if (op == 1) menuVehiculos();
        else if (op == 2) menuClientes();
        else if (op == 3) menuPrestamos();
    } while (op != 0);

    guardarTodo();
    liberarTodo();
    printf("Chao!\n");
    return 0;
}
