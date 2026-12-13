/* Comprueba que el compilador tiene OpenMP.
 *
 * Compilar:  gcc -O2 -std=c11 -fopenmp -o hola hola.c
 * Ejecutar:  ./hola
 */
#include <stdio.h>
#include <omp.h>

int main(void) {
    #pragma omp parallel
    {
        #pragma omp single
        printf("OpenMP funciona: %d hilos\n", omp_get_num_threads());
    }
    return 0;
}
