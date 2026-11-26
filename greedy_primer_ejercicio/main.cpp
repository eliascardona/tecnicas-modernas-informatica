#include <stdio.h>
#include <stdlib.h>

#define NUM_MONEDAS 8

void pintarEncabezado();
void pintarSaltoDeLinea();
void pintarSaltoDeLineaDoble();
void mostrarOpciones();
void ejecucionCompletaDelGreedy();
unsigned int encontrarMaximo(int arr[], int n);
void pintarInstrucciones();


int main() {
    pintarEncabezado();
    pintarInstrucciones();

    ejecucionCompletaDelGreedy();

    return 0;
}


void pintarEncabezado() {
    printf("UNIVERSIDAD AUTONOMA DE AGUASCALIENTES\n");
    printf("LITC - 9°\n");
    printf("ASIGNATURA: TEORIA DE TECNICAS MODERNAS DE INFORMATICA\n");
    printf("ALUMNO: ELIAS EDUARDO CARDONA RODRIGUEZ\n\n");
    printf("Ejercicio del dia 1 de octubre - Problema del cambio\n\n");
}


void pintarSaltoDeLinea() {
    printf("\n");
}


void pintarSaltoDeLineaDoble() {
    printf("\n\n");
}


void pintarInstrucciones() {
    pintarSaltoDeLinea();
    printf("\tPROBLEMA DEL CAMBIO\n");
    printf(" Monedas disponibles:\n");
    printf(" 25, 20, 15, 10, 7, 5, 3, 1\n");
    printf(" Ingrese el cambio a entregar: ");
}


void ejecucionCompletaDelGreedy() {

    unsigned int conjunto_candidatos[NUM_MONEDAS] =
        {25, 20, 15, 10, 7, 5, 3, 1};

    unsigned int conjunto_tabu[NUM_MONEDAS] = {0};

    unsigned int cantidad_cambio;
    unsigned int cambio_pendiente;
    unsigned int numero_monedas = 0;

    // Solicitar la cantidad de cambio.
    scanf("%u", &cantidad_cambio);

    cambio_pendiente = cantidad_cambio;

    /*
     * 1. FUNCION OBJETIVO
     * Minimizar el numero total de monedas utilizadas.
     */

    /*
     * 2. CONJUNTO DE CANDIDATOS
     * Contiene las monedas que podemos utilizar para formar el cambio.
     */

    /*
     * 4. PROCEDIMIENTO DE SOLUCION
     * Recorremos las monedas de mayor a menor y las agregamos
     * mientras puedan formar parte del cambio pendiente.
     */
    for (int i = 0; i < NUM_MONEDAS && cambio_pendiente > 0; i++) {

        unsigned int moneda = conjunto_candidatos[i];

        /*
         * 5. COMPLETABLE
         * Si la moneda no supera el cambio pendiente, podemos
         * continuar construyendo una solucion valida.
         */
        while (moneda <= cambio_pendiente) {

            /*
             * 6. FUNCION DE SELECCION
             * Seleccionamos la moneda de mayor denominacion
             * que pueda utilizarse en este momento.
             */
            cambio_pendiente = cambio_pendiente - moneda;
            numero_monedas++;

            /*
             * 3. CONJUNTO TABU
             * Una vez utilizada la moneda, la contamos como parte
             * de la solucion y no necesitamos almacenarla nuevamente.
             */
            conjunto_tabu[i]++;

        }
    }


    pintarSaltoDeLineaDoble();

    printf("Solucion:\n");

    for (int i = 0; i < NUM_MONEDAS; i++) {

        if (conjunto_tabu[i] > 0) {
            printf("%u centavos -> %u monedas\n",
                   conjunto_candidatos[i],
                   conjunto_tabu[i]);
        }
    }

    printf("Cambio entregado: %u centavos\n", cantidad_cambio);
    printf("Numero total de monedas: %u\n", numero_monedas);
}


unsigned int encontrarMaximo(int arr[], int n) {
    int max = arr[0];

    for (int i = 1; i < n; i++) {
        if (arr[i] > max)
            max = arr[i];
    }

    return max;
}

