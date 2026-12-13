/* Genera un fichero grande con un ID por línea, para medir tiempos.
 *
 * Compilar:  gcc -O2 -std=c11 -o generar generar.c
 * Ejecutar:  ./generar N DISTINTOS [semilla] > grande.txt
 *
 *   N          número de IDs (por ejemplo, 50000000)
 *   DISTINTOS  IDs diferentes, entre 3 y 100000 (por ejemplo, 10 o 100000)
 *
 * Frecuencias tipo Zipf (el k-ésimo ID aparece ~1/k veces), así que
 * los tres más frecuentes están bien definidos. Los IDs van de 1 a
 * 10 * DISTINTOS.
 */
#include <stdio.h>
#include <stdlib.h>

/* Generador xorshift64: rápido y igual en todos los sistemas. */
static unsigned long long estado;
static unsigned long long aleatorio(void) {
    estado ^= estado << 13;
    estado ^= estado >> 7;
    estado ^= estado << 17;
    return estado;
}
static double uniforme(void) {           /* en [0, 1) */
    return (aleatorio() >> 11) * (1.0 / 9007199254740992.0);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Uso: %s N DISTINTOS [semilla] > fichero.txt\n", argv[0]);
        return 1;
    }
    long long n = atoll(argv[1]);
    int distintos = atoi(argv[2]);
    estado = argc > 3 ? strtoull(argv[3], NULL, 10) : 2026;
    if (estado == 0) estado = 2026;
    /* Con más de 100000 IDs distintos (IDs hasta 10 * DISTINTOS), las copias
     * privadas de la versión con reduction no caben en una pila de 8 MB. */
    if (n <= 0 || distintos < 3 || distintos > 100000) {
        fprintf(stderr, "N debe ser positivo y DISTINTOS estar entre 3 y 100000\n");
        return 1;
    }

    /* Elegir DISTINTOS valores diferentes entre 1 y 10 * DISTINTOS. */
    int total = 10 * distintos;
    int *cand = malloc(total * sizeof(int));
    for (int i = 0; i < total; i++) cand[i] = i + 1;
    for (int i = 0; i < distintos; i++) {      /* Fisher-Yates parcial */
        int j = i + (int)(aleatorio() % (unsigned long long)(total - i));
        int t = cand[i]; cand[i] = cand[j]; cand[j] = t;
    }

    /* Probabilidades acumuladas tipo Zipf: 1, 1/2, 1/3, ... */
    double *acum = malloc(distintos * sizeof(double));
    double suma = 0.0;
    for (int k = 0; k < distintos; k++) { suma += 1.0 / (k + 1); acum[k] = suma; }
    for (int k = 0; k < distintos; k++) acum[k] /= suma;

    static char buffer[1 << 20];
    setvbuf(stdout, buffer, _IOFBF, sizeof(buffer));
    for (long long i = 0; i < n; i++) {
        double u = uniforme();
        int lo = 0, hi = distintos - 1;        /* búsqueda binaria */
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            if (acum[mid] > u) hi = mid; else lo = mid + 1;
        }
        printf("%d\n", cand[lo]);
    }

    fprintf(stderr, "Los tres más frecuentes deberían ser %d, %d y %d (producto %lld)\n",
            cand[0], cand[1], cand[2], (long long)cand[0] * cand[1] * cand[2]);
    free(cand); free(acum);
    return 0;
}
