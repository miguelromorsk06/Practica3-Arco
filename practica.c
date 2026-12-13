/* Práctica OpenMP: los tres IDs más frecuentes
 * (basado en el día 1 del Advent of Code 2026).
 *
 * Compilar:  make   (o gcc -O2 -std=c11 -fopenmp -o practica practica.c)
 * Ejecutar:  OMP_NUM_THREADS=4 ./practica fichero.txt VERSION
 *
 *   VERSION  0 secuencial      1 sin sincronizar   2 atomic
 *            3 critical        4 [id][hilo]        5 filas por hilo
 *            6 reduction
 *
 * Completad los TODO en orden: primero la versión 0 y producto_tres(),
 * que resuelven el problema en secuencial; después las versiones 1 a 6,
 * que paralelizan el recuento de la versión 0 de formas distintas.
 *
 * Todas las versiones reciben los n IDs en ids y un array hist de
 * max_id + 1 contadores a cero. Al terminar, hist[id] debe valer el
 * número de veces que aparece id. El programa mide solo ese recuento y
 * compara el histograma de cada versión con el de la versión 0.
 *
 * Quitad las líneas (void)... al completar cada función: solo están para
 * que el compilador no avise de parámetros sin usar.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

/* 0. Secuencial: vuestra solución y la referencia de las demás versiones. */
void v0_secuencial(const int *ids, long n, int max_id, long long *hist) {
    for(long i=0;i<n;i++){
        hist[ids[i]]++;
    }//done
}

/* Devuelve el producto de los tres IDs que aparecen más veces en hist. */
long long producto_tres(const long long *hist, int max_id) {
    (void)max_id;
    /* TODO: buscad los tres IDs con más apariciones, recorriendo hist
     * una sola vez, y devolved su producto. */
    int ids[3]={0,1,2};
    
    for(int id =3;id<max_id;id++){
        if(hist[id] > hist[ids[0]]){
            ids[2] = ids[1];
            ids[1] = ids[0];
            ids[0] = id;
        }else if (hist[id] > hist[ids[1]]){
            ids[2] = ids[1];
            ids[1] = id;
            continue;
        }else if (hist[id] > hist[ids[2]]){
            ids[2] = id;
            continue;
        }
        
        
    }//done
    return (long long)ids[0] * ids[1] * ids[2];
    
}

/* 1. Sin sincronizar. */
void v1_sin_sincronizar(const int *ids, long n, int max_id, long long *hist) {
    /* TODO: copiad el recuento de la versión 0 y repartid sus iteraciones
     * entre los hilos, sin ninguna sincronización. Ejecutadla varias veces. */
    #pragma omp parallel for
    for(long i=0;i<n;i++){
        hist[ids[i]]++;
    }
}

/* 2. atomic. */
void v2_atomic(const int *ids, long n, int max_id, long long *hist) {
    /* TODO: como la versión 1, pero protegiendo cada incremento con atomic. */
    #pragma omp parallel for
    for(long i=0;i<n;i++){
        #pragma omp atomic
        hist[ids[i]]++;
    }//done
}

/* 3. critical. */
void v3_critical(const int *ids, long n, int max_id, long long *hist) {
    /* TODO: como la versión 1, pero protegiendo cada incremento con critical. */
     #pragma omp parallel
    for(long i=0;i<n;i++){
        #pragma omp critical
        hist[ids[i]]++;
    }//done
}

/* 4. Un contador por hilo e ID, guardados como hist_hilo[id][hilo]:
 *    los contadores de los distintos hilos para un mismo ID quedan seguidos. */
void v4_id_hilo(const int *ids, long n, int max_id, long long *hist) {
    int T = omp_get_max_threads();
    long long *hh = calloc((size_t)(max_id + 1) * T, sizeof(long long));
  

    /* TODO: cada hilo cuenta en sus propios contadores, sin sincronizar:
     * el contador del ID id para el hilo t es hh[(size_t)id * T + t].
     * Las iteraciones se reparten entre los hilos. */
    #pragma omp parallel for schedule(static)
    for(long i=0;i<n;i++){
        int t = omp_get_thread_num();
        int id = ids[i];
        hh[(size_t)id * T + t]++;
    }
    //done
    /* Suma final (secuencial). */
    for (int id = 0; id <= max_id; id++)
        for (int t = 0; t < T; t++)
            hist[id] += hh[(size_t)id * T + t];
    free(hh);
}

/* 5. Una fila contigua por hilo: hist_hilo[hilo][id].
 *    F es el tamaño de fila redondeado a 8 long long (64 bytes). */
void v5_filas(const int *ids, long n, int max_id, long long *hist) {
    int T = omp_get_max_threads();
    size_t F = ((size_t)(max_id + 1) + 7) / 8 * 8;
    long long *hh = omp_aligned_alloc(64, F * T * sizeof(long long), omp_default_mem_alloc);
    memset(hh, 0, F * T * sizeof(long long));
   

    /* TODO: como la versión 4, pero el contador del ID id para el hilo t
     * es hh[F * t + id]: cada hilo cuenta en su propia fila. */
    #pragma omp parallel for schedule(static)
    for(long i=0;i<n;i++){
        int t = omp_get_thread_num();
        int id = ids[i];
        hh[F * t + id]++;
    }//done
    for (int t = 0; t < T; t++)
        for (int id = 0; id <= max_id; id++)
            hist[id] += hh[F * t + id];
    omp_free(hh, omp_default_mem_alloc);
}

/* 6. reduction sobre el array. */
void v6_reduction(const int *ids, long n, int max_id, long long *hist) {
    (void)ids; (void)n; (void)max_id; (void)hist;
    /* TODO: copiad el recuento de la versión 0 y repartid sus iteraciones
     * con una reducción sobre hist. */
    #pragma omp parallel for reduction(+:hist[:max_id + 1])
    for(long i=0;i<n;i++){
        hist[ids[i]]++;
    }//done
        
    
    
    
    
}

/* ---------------------------------------------------------------
 * A partir de aquí no hay que modificar nada.
 * --------------------------------------------------------------- */

typedef void (*version_t)(const int *, long, int, long long *);
static const version_t versiones[] = {v0_secuencial, v1_sin_sincronizar, v2_atomic,
                                      v3_critical, v4_id_hilo, v5_filas, v6_reduction};
static const char *nombres[] = {"secuencial", "sin sincronizar", "atomic", "critical",
                                "[id][hilo]", "filas por hilo", "reduction"};

static int *leer_ids(const char *nombre, long *n) {
    FILE *f = fopen(nombre, "r");
    if (f == NULL) { fprintf(stderr, "No se puede abrir %s\n", nombre); exit(1); }
    long cap = 1024, usados = 0;
    int *ids = malloc(cap * sizeof(int));
    int id;
    while (fscanf(f, "%d", &id) == 1) {
        if (usados == cap) { cap *= 2; ids = realloc(ids, cap * sizeof(int)); }
        ids[usados++] = id;
    }
    fclose(f);
    *n = usados;
    return ids;
}

static long long suma(const long long *hist, int max_id) {
    long long s = 0;
    for (int id = 0; id <= max_id; id++) s += hist[id];
    return s;
}

int main(int argc, char *argv[]) {
    if (argc != 3) { fprintf(stderr, "Uso: %s fichero VERSION(0-6)\n", argv[0]); return 1; }
    int v = atoi(argv[2]);
    if (v < 0 || v > 6) { fprintf(stderr, "VERSION debe estar entre 0 y 6\n"); return 1; }

    long n;
    int *ids = leer_ids(argv[1], &n);
    int max_id = 0;
    for (long i = 0; i < n; i++) if (ids[i] > max_id) max_id = ids[i];

    /* Referencia: el histograma de la versión 0. */
    long long *ref  = calloc(max_id + 1, sizeof(long long));
    long long *hist = calloc(max_id + 1, sizeof(long long));
    v0_secuencial(ids, n, max_id, ref);
    long long sref = suma(ref, max_id);
    if (v > 0 && sref != n) {
        fprintf(stderr, "La versión 0 cuenta %lld IDs de %ld: completadla antes que las demás.\n",
                sref, n);
        return 1;
    }

    double t0 = omp_get_wtime();
    versiones[v](ids, n, max_id, hist);
    double t = omp_get_wtime() - t0;

    printf("Versión %d (%s), %d hilos\n", v, nombres[v], omp_get_max_threads());
    printf("Resultado: %lld\n", producto_tres(hist, max_id));
    if (v == 0) {
        long long s = suma(hist, max_id);
        if (s == n) printf("Histograma: cuenta los %ld IDs\n", n);
        else        printf("Histograma INCORRECTO: cuenta %lld IDs de %ld\n", s, n);
    } else {
        int ok = memcmp(hist, ref, (max_id + 1) * sizeof(long long)) == 0;
        printf("Histograma %s\n", ok ? "correcto (igual que el de la versión 0)" : "INCORRECTO");
    }
    printf("Tiempo del recuento: %.3f ms\n", t * 1000.0);
    free(ids); free(ref); free(hist);
    return 0;
}
