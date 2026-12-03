#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <math.h>

#define NOMBRE_ARCHIVO "tspgr21"
#define NUMERO_CIUDADES 21
#define TAMANO_CADENA 256
#define MAX_GENERACIONES 256


/* Estructura principal del problema TSP */
typedef struct {

    char nombre[128];
    char tipo[32];

    unsigned int dimension;

    char tipo_pesos[32];
    char formato_pesos[32];

    unsigned int distancias[NUMERO_CIUDADES][NUMERO_CIUDADES];

} TSP;

/* Cada elemento representa una ciudad dentro de una ruta.
   peso_siguiente es la distancia desde esta ciudad hasta la siguiente. */
typedef struct {
    unsigned int identificador;
    unsigned int peso_siguiente;
} CiudadSolucion;

/* Una solucion contiene la ruta completa y su costo total. */
typedef struct {
    CiudadSolucion ciudades[NUMERO_CIUDADES];
    unsigned long long distancia_total;
} SolucionTSP;


/* Funciones de presentacion */
void pintarEncabezado();
void pintarSaltoDeLinea();
void pintarSaltoDeLineaDoble();
void pintarInstrucciones();

/* Funciones de archivos */
FILE *abrirArchivo(int argc, char *argv[]);
int interpretarEncabezado(FILE *archivo, TSP *instancia);
int leerSeccionDistancias(FILE *archivo, TSP *instancia);

/* Funciones de procesamiento */
int leerValor(FILE *archivo, unsigned int *valor);

int cargarMatrizCompleta(FILE *archivo, TSP *instancia);
int cargarMatrizInferior(FILE *archivo, TSP *instancia);
int cargarMatrizSuperior(FILE *archivo, TSP *instancia);

/* Funciones de consulta y presentacion */
unsigned int obtenerDistancia(
    TSP *instancia,
    unsigned int ciudad_origen,
    unsigned int ciudad_destino
);

void mostrarInformacion(TSP *instancia);
void pintarMatriz(TSP *instancia);

void calcularPesosSolucion(TSP *instancia, SolucionTSP *solucion);
void generarSolucionAleatoria(TSP *instancia, SolucionTSP *solucion);
void generarVecinoPorInversion(
    TSP *instancia,
    SolucionTSP *solucionActual,
    SolucionTSP *solucionVecina
);

int ciudadYaExiste(
    SolucionTSP *solucion,
    unsigned int cantidad,
    unsigned int identificador
);

void pintarSolucion(SolucionTSP *solucion);


/* PROGRAMA PRINCIPAL */
int main(int argc, char *argv[]) {

    /* Inicializar el generador aleatorio una sola vez */
    srand((unsigned int)time(NULL));

    pintarEncabezado();
    pintarInstrucciones();

    TSP instancia = {0};

    FILE *archivo = abrirArchivo(argc, argv);

    if (archivo == NULL) {

        printf("ERROR: No se pudo abrir el archivo de entrada.\n");

        return EXIT_FAILURE;
    }

    pintarSaltoDeLinea();

    printf("Archivo abierto correctamente.\n");

    /* Interpretar el encabezado TSPLIB */
    if (!interpretarEncabezado(archivo, &instancia)) {

        printf("ERROR: No se pudo interpretar el encabezado.\n");

        fclose(archivo);

        return EXIT_FAILURE;
    }

    /* Leer y construir la matriz de distancias */
    if (!leerSeccionDistancias(archivo, &instancia)) {

        printf("ERROR: No se pudo leer la matriz de distancias.\n");

        fclose(archivo);

        return EXIT_FAILURE;
    }

    fclose(archivo);

    pintarSaltoDeLineaDoble();

    mostrarInformacion(&instancia);

    pintarSaltoDeLineaDoble();

    //pintarMatriz(&instancia);

    pintarSaltoDeLineaDoble();

    /* fin de las funciones para leer el archivo y generar la matriz */

    SolucionTSP solucionInicial = {0};
    SolucionTSP vecinoInversion = {0};

    /* Generar una ruta aleatoria y calcular sus distancias. */
    generarSolucionAleatoria(&instancia, &solucionInicial);

    printf("\nSolucion inicial aleatoria:\n");
    //pintarSolucion(&solucionInicial);

    /* Generar un vecino por inversion y recalcular sus distancias. */
    generarVecinoPorInversion(
        &instancia,
        &solucionInicial,
        &vecinoInversion
    );

    printf("\nVecino por inversion de segmento:\n");
    //pintarSolucion(&vecinoInversion);


    double temp_inicial = 100.0;
    double temp_final = 72.0;
    double temp_actual = temp_inicial;

    // Factor de enfriamiento
    double fact_enfri = 0.9;

    // Cantidad de iteraciones por generación
    unsigned int num_iteraciones = 10;

    // Contador de generaciones
    unsigned int cont = 0;

    // Almacenar el mejor peso de cada generación
    unsigned long long mejor_peso_generacion[MAX_GENERACIONES] = {0};

    // Solucion que camina y se actualiza a lo largo de las iteraciones
    // (es la que realmente evoluciona dentro de cada generación;
    // solucionInicial solo marca el punto de partida de la generación)
    SolucionTSP solucionActual = {0};

    // Mejor solucion encontrada en todo el proceso (todas las generaciones)
    SolucionTSP mejorSolucionGlobal = {0};
    unsigned long long mejor_peso_global = 0;
    int mejor_peso_global_inicializado = 0;

    do {

        // Generar una nueva solución inicial aleatoria
        generarSolucionAleatoria(&instancia, &solucionInicial);

        // La caminata de esta generación arranca en la solución inicial
        solucionActual = solucionInicial;

        // Inicializar el mejor peso con el costo de la solución inicial
        mejor_peso_generacion[cont] = solucionActual.distancia_total;

        for (unsigned int i = 0; i < num_iteraciones; i++) {

            // Generar una solución vecina a partir de la solución actual
            // de la caminata (no siempre de la solución inicial)
            generarVecinoPorInversion(
                &instancia,
                &solucionActual,
                &vecinoInversion
            );

            // Obtener el peso de la solución vecina
            unsigned long long peso_actual = vecinoInversion.distancia_total;

            // DELTA: diferencia entre el costo de la vecina y el de la actual
            double delta = (double)peso_actual - (double)solucionActual.distancia_total;

            if (delta <= 0) {

                // La vecina es igual o mejor: se acepta siempre
                solucionActual = vecinoInversion;

            } else {

                // La vecina es peor: se acepta con la probabilidad de Metropolis
                double probabilidad_formula = exp(-delta / temp_actual);
                double probabilidad_aleatoria_por_iter = rand() / (RAND_MAX + 1.0);

                if (probabilidad_aleatoria_por_iter < probabilidad_formula) {
                    solucionActual = vecinoInversion;
                }
            }

            // Comparar y conservar el mejor peso visto en esta generación
            if (solucionActual.distancia_total < mejor_peso_generacion[cont]) {

                mejor_peso_generacion[cont] = solucionActual.distancia_total;
            }

            // Comparar y conservar la mejor solucion vista en todo el proceso
            if (!mejor_peso_global_inicializado ||
                solucionActual.distancia_total < mejor_peso_global) {

                mejor_peso_global = solucionActual.distancia_total;
                mejorSolucionGlobal = solucionActual;
                mejor_peso_global_inicializado = 1;
            }
        }

        // Mostrar el mejor peso de la generación
        printf(
            "Mejor peso de la generacion [%u]: %llu\n",
            cont,
            mejor_peso_generacion[cont]
        );

        cont++;

        // Aplicar enfriamiento
        temp_actual = temp_actual * fact_enfri;

    } while (temp_actual >= temp_final && cont < MAX_GENERACIONES);

    pintarSaltoDeLineaDoble();

    printf("Mejor solucion encontrada en todo el proceso:\n");
    pintarSolucion(&mejorSolucionGlobal);


    return EXIT_SUCCESS;
}


/* FUNCIONES PARA GENERAR SOLUCIONES */

/*
    Calcula el peso de cada tramo de la ruta.

    Cada ciudad guarda la distancia hacia la ciudad siguiente.
    La ultima ciudad guarda la distancia de regreso a la primera.
    De esta manera, la suma de los pesos representa el costo del ciclo TSP.
*/
void calcularPesosSolucion(TSP *instancia, SolucionTSP *solucion) {

    solucion->distancia_total = 0;

    for (unsigned int i = 0; i < instancia->dimension; i++) {

        unsigned int siguiente = (i + 1) % instancia->dimension;

        unsigned int origen = solucion->ciudades[i].identificador;
        unsigned int destino = solucion->ciudades[siguiente].identificador;

        solucion->ciudades[i].peso_siguiente = obtenerDistancia(instancia, origen, destino);
                                               // retorna instancia->distancias[origen][destino];  esto ocurre porque las distancias son simétricas


        solucion->distancia_total += solucion->ciudades[i].peso_siguiente;
    }
}


/* Genera una permutacion aleatoria y calcula sus pesos asociados. */
void generarSolucionAleatoria(TSP *instancia, SolucionTSP *solucion) {
    unsigned int identificadorAleatorio;

    /* La ciudad 0 siempre será el origen. */
    solucion->ciudades[0].identificador = 0;
    solucion->ciudades[0].peso_siguiente = 0;

    /* Generar las demás ciudades sin repetir identificadores. */
    for (unsigned int i = 1; i < instancia->dimension; i++) {

        do {
            identificadorAleatorio = 1 + (unsigned int)(rand() % (instancia->dimension - 1));

        } while (
            ciudadYaExiste(solucion, i, identificadorAleatorio)
        );

        solucion->ciudades[i].identificador = identificadorAleatorio;
        solucion->ciudades[i].peso_siguiente = 0;
    }

    calcularPesosSolucion(instancia, solucion);
}


/*
    Genera un vecino invirtiendo un segmento de la ruta actual.
    Despues de modificar el orden, vuelve a calcular todos los pesos,
    porque las distancias dependen de las ciudades consecutivas.
*/
void generarVecinoPorInversion(
    TSP *instancia,
    SolucionTSP *solucionActual,
    SolucionTSP *solucionVecina
) {

    unsigned int inicio;
    unsigned int fin;
    unsigned int temporal;

    /* Copiar los identificadores de la solución actual. */
    for (unsigned int i = 0; i < instancia->dimension; i++) {

        solucionVecina->ciudades[i].identificador = solucionActual->ciudades[i].identificador;
    }

    /* Seleccionar dos posiciones para delimitar el segmento. */
    inicio = 1 + (unsigned int)(rand() % (instancia->dimension - 2));

    fin = inicio + 1 + (unsigned int)(
        rand() % (instancia->dimension - inicio - 1)
    );

    /* Invertir el segmento seleccionado. */
    while (inicio < fin) {

        temporal = solucionVecina->ciudades[inicio].identificador;

        solucionVecina->ciudades[inicio].identificador = solucionVecina->ciudades[fin].identificador;

        solucionVecina->ciudades[fin].identificador = temporal;

        inicio++;
        fin--;
    }

    /*
        Verificar que la solución vecina no contenga
        identificadores de ciudades repetidos.
    */
    for (unsigned int i = 0; i < instancia->dimension; i++) {

        if (ciudadYaExiste(
                solucionVecina,
                i,
                solucionVecina->ciudades[i].identificador
            )) {

            /* Restaurar la solución original si existe un error. */
            for (unsigned int j = 0; j < instancia->dimension; j++) {

                solucionVecina->ciudades[j].identificador =
                    solucionActual->ciudades[j].identificador;
            }

            break;
        }
    }

    /* Actualizar pesos y costo total de la ruta. */
    calcularPesosSolucion(instancia, solucionVecina);
}

/*
    Verifica si una ciudad ya existe dentro de las primeras
    'cantidad' posiciones de una solucion.

    Retorna: 1 si la ciudad ya existe o 0 si la ciudad no existe.
*/
int ciudadYaExiste(
    SolucionTSP *solucion,
    unsigned int cantidad,
    unsigned int identificador
) {

    for (unsigned int i = 0; i < cantidad; i++) {

        if (solucion->ciudades[i].identificador == identificador) {
            return 1;
        }
    }

    return 0;
}



/* Imprime la ruta, el peso de cada tramo y el costo total. */
void pintarSolucion(SolucionTSP *solucion) {

    for (unsigned int i = 0; i < NUMERO_CIUDADES; i++) {
        printf(
            "Ciudad %u -> distancia a la siguiente: %u\n",
            solucion->ciudades[i].identificador,
            solucion->ciudades[i].peso_siguiente
        );
    }

    printf("Distancia total del recorrido: %llu\n",
           solucion->distancia_total);
}


/* FUNCIONES DE PRESENTACION */

void pintarEncabezado() {

    printf("UNIVERSIDAD AUTONOMA DE AGUASCALIENTES\n");
    printf("LITC - 9°\n");
    printf("ASIGNATURA: TEORIA DE TECNICAS MODERNAS DE INFORMATICA\n");
    printf("ALUMNO: ELIAS EDUARDO CARDONA RODRIGUEZ\n\n");

    printf("PROBLEMA DEL VIAJERO - TSP\n\n");
}


void pintarSaltoDeLinea() {
    printf("\n");
}


void pintarSaltoDeLineaDoble() {
    printf("\n\n");
}


void pintarInstrucciones() {

    pintarSaltoDeLinea();

    printf("\tMENU\n");
    printf(" Instancia: GR21\n");
    printf(" Numero de ciudades: %u\n", NUMERO_CIUDADES);
}


/* FUNCIONES DE ARCHIVOS */

/*
    Abre el archivo de entrada.

    Si se proporciona un argumento:

        ./tsp tspgr21.txt

    Se utiliza directamente ese archivo.

    Si no se proporcionan argumentos, se buscan:

        tspgr21.tsp
        tspgr21.txt
        tspgr21
*/
FILE *abrirArchivo(int argc, char *argv[]) {

    FILE *archivo = NULL;

    if (argc > 1) {

        archivo = fopen(argv[1], "r");

        return archivo;
    }

    const char *extensiones[] = {
        ".tsp",
        ".txt",
        ""
    };

    char nombre_archivo[128];

    for (unsigned int i = 0; i < 3; i++) {

        snprintf(
            nombre_archivo,
            sizeof(nombre_archivo),
            "%s%s",
            NOMBRE_ARCHIVO,
            extensiones[i]
        );

        archivo = fopen(nombre_archivo, "r");

        if (archivo != NULL) {

            printf("Archivo seleccionado: %s\n", nombre_archivo);

            return archivo;
        }
    }

    return NULL;
}


/*
    Interpreta los metadatos del encabezado TSPLIB.

    Obtiene:
        NAME
        TYPE
        DIMENSION
        EDGE_WEIGHT_TYPE
        EDGE_WEIGHT_FORMAT

    La lectura termina al encontrar EDGE_WEIGHT_SECTION.
*/
int interpretarEncabezado(FILE *archivo, TSP *instancia) {

    char linea[TAMANO_CADENA];

    int seccion_encontrada = 0;

    while (fgets(linea, sizeof(linea), archivo) != NULL) {

        /* Identificar el comienzo de los datos */
        if (strcmp(
                linea,
                "EDGE_WEIGHT_SECTION\n"
            ) == 0 ||
            strcmp(
                linea,
                "EDGE_WEIGHT_SECTION\r\n"
            ) == 0 ||
            strcmp(
                linea,
                "EDGE_WEIGHT_SECTION"
            ) == 0) {

            seccion_encontrada = 1;

            break;
        }

        char *separador = strchr(linea, ':');

        if (separador == NULL) {
            continue;
        }

        *separador = '\0';

        char *clave = linea;
        char *valor = separador + 1;

        /* Eliminar espacios al inicio de la clave */
        while (isspace((unsigned char)*clave)) {
            clave++;
        }

        /* Eliminar espacios al inicio del valor */
        while (isspace((unsigned char)*valor)) {
            valor++;
        }

        /* Eliminar espacios al final de la clave */
        char *fin = clave + strlen(clave);

        while (fin > clave && isspace((unsigned char)*(fin - 1))) {
            *(--fin) = '\0';
        }

        /* Eliminar saltos de linea y espacios finales del valor */
        valor[strcspn(valor, "\r\n")] = '\0';

        fin = valor + strlen(valor);

        while (fin > valor && isspace((unsigned char)*(fin - 1))) {
            *(--fin) = '\0';
        }

        if (strcmp(clave, "NAME") == 0) {

            snprintf(
                instancia->nombre,
                sizeof(instancia->nombre),
                "%s",
                valor
            );

        } else if (strcmp(clave, "TYPE") == 0) {

            snprintf(
                instancia->tipo,
                sizeof(instancia->tipo),
                "%s",
                valor
            );

        } else if (strcmp(clave, "DIMENSION") == 0) {

            char *fin_numero;

            errno = 0;

            unsigned long dimension = strtoul(
                valor,
                &fin_numero,
                10
            );

            if (errno != 0 ||
                fin_numero == valor ||
                *fin_numero != '\0' ||
                dimension != NUMERO_CIUDADES) {

                printf(
                    "ERROR: La dimension debe ser exactamente %u.\n",
                    NUMERO_CIUDADES
                );

                return 0;
            }

            instancia->dimension = (unsigned int)dimension;

        } else if (strcmp(clave, "EDGE_WEIGHT_TYPE") == 0) {

            snprintf(
                instancia->tipo_pesos,
                sizeof(instancia->tipo_pesos),
                "%s",
                valor
            );

        } else if (strcmp(clave, "EDGE_WEIGHT_FORMAT") == 0) {

            snprintf(
                instancia->formato_pesos,
                sizeof(instancia->formato_pesos),
                "%s",
                valor
            );
        }
    }

    if (!seccion_encontrada) {
        return 0;
    }

    if (instancia->dimension != NUMERO_CIUDADES) {
        return 0;
    }

    if (strcmp(instancia->tipo, "TSP") != 0) {

        printf("ERROR: El tipo de problema no es TSP.\n");

        return 0;
    }

    if (strcmp(instancia->tipo_pesos, "EXPLICIT") != 0) {

        printf("ERROR: Solo se admite EDGE_WEIGHT_TYPE EXPLICIT.\n");

        return 0;
    }

    return 1;
}


/* FUNCIONES DE LECTURA DE DISTANCIAS */

/*
    Lee un valor numerico del archivo.

    Los valores se leen como cadenas para detectar
    posibles errores de formato y el marcador EOF.
*/
int leerValor(FILE *archivo, unsigned int *valor) {

    char token[64];

    if (fscanf(archivo, "%63s", token) != 1) {
        return 0;
    }

    char *fin;

    errno = 0;

    unsigned long numero = strtoul(token, &fin, 10);

    if (errno != 0 ||
        fin == token ||
        *fin != '\0' ||
        numero > UINT_MAX) {

        return 0;
    }

    *valor = (unsigned int)numero;

    return 1;
}


/*
    Carga una matriz completa.

    FULL_MATRIX almacena todos los valores
    de la matriz, incluyendo ambas mitades.
*/
int cargarMatrizCompleta(FILE *archivo, TSP *instancia) {

    unsigned int n = instancia->dimension;

    for (unsigned int i = 0; i < n; i++) {

        for (unsigned int j = 0; j < n; j++) {

            unsigned int valor;

            if (!leerValor(archivo, &valor)) {
                return 0;
            }

            instancia->distancias[i][j] = valor;
        }
    }

    return 1;
}


/*
    Carga una matriz triangular inferior.

    Admite:
        LOWER_DIAG_ROW
        LOWER_ROW

    Reconstruye la mitad superior aprovechando
    la simetria de la matriz.
*/
int cargarMatrizInferior(FILE *archivo, TSP *instancia) {

    unsigned int n = instancia->dimension;

    int incluir_diagonal =
        strcmp(instancia->formato_pesos, "LOWER_DIAG_ROW") == 0;

    for (unsigned int i = 0; i < n; i++) {

        unsigned int limite = incluir_diagonal ? i + 1 : i;

        for (unsigned int j = 0; j < limite; j++) {

            unsigned int valor;

            if (!leerValor(archivo, &valor)) {
                return 0;
            }

            instancia->distancias[i][j] = valor;

            /* Reconstruccion de la matriz simetrica */
            instancia->distancias[j][i] = valor;
        }
    }

    return 1;
}


/*
    Carga una matriz triangular superior.

    Admite:
        UPPER_DIAG_ROW
        UPPER_ROW

    Reconstruye la mitad inferior aprovechando
    la simetria de la matriz.
*/
int cargarMatrizSuperior(FILE *archivo, TSP *instancia) {

    unsigned int n = instancia->dimension;

    int incluir_diagonal =
        strcmp(instancia->formato_pesos, "UPPER_DIAG_ROW") == 0;

    for (unsigned int i = 0; i < n; i++) {

        unsigned int inicio = incluir_diagonal ? i : i + 1;

        for (unsigned int j = inicio; j < n; j++) {

            unsigned int valor;

            if (!leerValor(archivo, &valor)) {
                return 0;
            }

            instancia->distancias[i][j] = valor;

            /* Reconstruccion de la matriz simetrica */
            instancia->distancias[j][i] = valor;
        }
    }

    return 1;
}


/*
    Selecciona la funcion de lectura correspondiente
    al formato declarado en el encabezado.
*/
int leerSeccionDistancias(FILE *archivo, TSP *instancia) {

    if (strcmp(instancia->formato_pesos, "FULL_MATRIX") == 0) {

        return cargarMatrizCompleta(archivo, instancia);

    } else if (
        strcmp(instancia->formato_pesos, "LOWER_DIAG_ROW") == 0 ||
        strcmp(instancia->formato_pesos, "LOWER_ROW") == 0
    ) {

        return cargarMatrizInferior(archivo, instancia);

    } else if (
        strcmp(instancia->formato_pesos, "UPPER_DIAG_ROW") == 0 ||
        strcmp(instancia->formato_pesos, "UPPER_ROW") == 0
    ) {

        return cargarMatrizSuperior(archivo, instancia);
    }

    printf(
        "ERROR: Formato de matriz no soportado: %s\n",
        instancia->formato_pesos
    );

    return 0;
}


/* FUNCIONES DE CONSULTA Y PRESENTACION */

/*
    Consulta la distancia entre dos ciudades.

    Los indices comienzan en cero.

    Ciudad 1 = indice 0.
    Ciudad 2 = indice 1.
    Ciudad 21 = indice 20.
*/
unsigned int obtenerDistancia(
    TSP *instancia,
    unsigned int ciudad_origen,
    unsigned int ciudad_destino
) {

    if (ciudad_origen >= instancia->dimension ||
        ciudad_destino >= instancia->dimension) {

        printf("ERROR: Indice de ciudad fuera de rango.\n");

        return 0;
    }

    return instancia->distancias[ciudad_origen][ciudad_destino];
}


/*
    Muestra la informacion general de la instancia.
*/
void mostrarInformacion(TSP *instancia) {

    printf("\tINFORMACION DE LA INSTANCIA\n\n");

    printf(" Nombre: %s\n", instancia->nombre);
    printf(" Tipo: %s\n", instancia->tipo);

    printf(" Numero de ciudades: %u\n", instancia->dimension);

    printf(" Tipo de pesos: %s\n", instancia->tipo_pesos);

    printf(" Formato original: %s\n", instancia->formato_pesos);

    printf(
        " Elementos de la matriz: %u\n",
        instancia->dimension * instancia->dimension
    );

    printf(
        " Memoria de la matriz: %zu bytes\n",
        sizeof(instancia->distancias)
    );
}


/*
    Imprime la matriz completa de distancias.
*/
void pintarMatriz(TSP *instancia) {

    unsigned int n = instancia->dimension;

    printf("\tMATRIZ DE DISTANCIAS\n\n");

    printf("      ");

    for (unsigned int j = 0; j < n; j++) {
        printf("%6u", j);
    }

    pintarSaltoDeLinea();

    for (unsigned int i = 0; i < n; i++) {

        printf("%5u ", i);

        for (unsigned int j = 0; j < n; j++) {

            printf(
                "%6u",
                obtenerDistancia(instancia, i, j)
            );
        }

        pintarSaltoDeLinea();
    }
}