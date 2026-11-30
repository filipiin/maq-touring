#include "mt.h"
#include <stdio.h>
#include <string.h>

int mt_inicializar(MaquinaTuring *mt, const Transicao *delta, int n_delta,
                   int q0, int q_aceita, int q_rejeita,
                   const char *entrada, size_t len)
{
    if (len + 2 > TAPE_SIZE) return -1;

    memset(mt->fita, BRANCO, TAPE_SIZE);
    memcpy(mt->fita, entrada, len);

    mt->cabecote  = 0;
    mt->estado    = q0;
    mt->q_aceita  = q_aceita;
    mt->q_rejeita = q_rejeita;
    mt->delta     = delta;
    mt->n_delta   = n_delta;
    mt->passos    = 0;
    mt->overflow  = 0;
    return 0;
}

int mt_passo(MaquinaTuring *mt)
{
    if (mt->estado == mt->q_aceita || mt->estado == mt->q_rejeita)
        return 1;

    char lido = mt->fita[mt->cabecote];

    const Transicao *t = NULL;
    for (int i = 0; i < mt->n_delta; i++) {
        if (mt->delta[i].origem == mt->estado && mt->delta[i].le == lido) {
            t = &mt->delta[i];
            break;
        }
    }

    if (t == NULL) {                       /* δ parcial → rejeição */
        mt->estado = mt->q_rejeita;
        return 1;
    }

    mt->fita[mt->cabecote] = t->escreve;   /* 1) escreve  */
    mt->cabecote += t->move;               /* 2) move     */
    mt->estado = t->destino;               /* 3) transita */
    mt->passos++;

    if (mt->cabecote < 0 || mt->cabecote >= TAPE_SIZE) {
        mt->overflow = 1;
        mt->estado = mt->q_rejeita;
        return 1;
    }
    return 0;
}

int mt_executar(MaquinaTuring *mt, unsigned long limite_passos)
{
    while (!mt_passo(mt)) {
        if (mt->passos >= limite_passos) {
            mt->estado = mt->q_rejeita;    /* não terminou ≠ rejeitou */
            return 0;
        }
    }
    return mt->estado == mt->q_aceita;
}

void mt_imprimir_fita(const MaquinaTuring *mt)
{
    int lo = mt->cabecote, hi = mt->cabecote;
    for (int i = 0; i < TAPE_SIZE; i++) {
        if (mt->fita[i] != BRANCO) {
            if (i < lo) lo = i;
            if (i > hi) hi = i;
        }
    }
    if (lo > 0) lo--;
    if (hi < TAPE_SIZE - 1) hi++;

    printf("| ");
    for (int i = lo; i <= hi; i++) {
        char c = mt->fita[i];
        printf("%c ", (c >= 32 && c < 127) ? c : '.');
    }
    printf("|\n  ");
    for (int i = lo; i <= hi; i++)
        printf("%s", (i == mt->cabecote) ? "^ " : "  ");
    printf("\n");
}