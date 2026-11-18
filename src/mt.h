#ifndef MT_H
#define MT_H

#include <stddef.h>

#define TAPE_SIZE 512
#define BRANCO    '_'

typedef enum { ESQ = -1, DIR = +1 } Movimento;

typedef struct {
    int       origem;
    char      le;
    int       destino;
    char      escreve;
    Movimento move;
} Transicao;

typedef struct {
    char             fita[TAPE_SIZE];
    int              cabecote;
    int              estado;
    int              q_aceita;
    int              q_rejeita;
    const Transicao *delta;
    int              n_delta;
    unsigned long    passos;
    int              overflow;   /* 1 se o cabeçote saiu da fita */
} MaquinaTuring;

/* Inicializa a fita com a entrada; retorna 0 em sucesso, -1 se não couber. */
int  mt_inicializar(MaquinaTuring *mt, const Transicao *delta, int n_delta,
                    int q0, int q_aceita, int q_rejeita,
                    const char *entrada, size_t len);

/* Executa um passo. Retorna 1 se parou (aceita/rejeita/overflow), 0 se continua. */
int  mt_passo(MaquinaTuring *mt);

/* Executa até parar ou até limite_passos. Retorna 1 aceita, 0 rejeita. */
int  mt_executar(MaquinaTuring *mt, unsigned long limite_passos);

/* Imprime a fita com marcador '^' sob o cabeçote. */
void mt_imprimir_fita(const MaquinaTuring *mt);

#endif