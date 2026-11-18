
c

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
