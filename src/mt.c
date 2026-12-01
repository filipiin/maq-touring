#include "mt.h"
#include "protocolo.h"
#include <stdio.h>

int mt_traco_ativo = 0;

/* ---------- busca na tabela ---------- */

static const Transicao *busca(const MaquinaTuring *mt, uint16_t lido)
{
    for (int i = 0; i < mt->n_delta; i++) {
        const Transicao *t = &mt->delta[i];
        if (t->origem != mt->estado) continue;
        if (t->le != S_ANY && t->le != lido) continue;
        return t;                       /* primeira regra vence */
    }
    return NULL;
}

/* ---------- inicializacao ---------- */

int mt_inicializar(MaquinaTuring *mt, const Transicao *delta, int n,
                   int q0, int qa, int qr,
                   const uint16_t *entrada, size_t len)
{
    if (len + 8 > TAPE_SIZE) return -1;

    for (int i = 0; i < TAPE_SIZE; i++) mt->fita[i] = S_BRANCO;
    for (size_t i = 0; i < len; i++)    mt->fita[i] = entrada[i];

    mt->cabecote = 0;
    mt->estado   = q0;
    mt->q_aceita = qa;
    mt->q_rejeita = qr;
    mt->delta    = delta;
    mt->n_delta  = n;
    mt->passos   = 0;
    mt->overflow = 0;
    mt->hook     = NULL;
    mt->hook_estado = -1;

    mt->u_le = S_BRANCO; mt->u_escreve = S_KEEP;
    mt->u_move = 0; mt->u_destino = q0;
    mt->u_hook = 0; mt->u_pos_antes = 0;
    return 0;
}

void mt_instalar_hook(MaquinaTuring *mt, MT_Hook h, int estado)
{
    mt->hook = h;
    mt->hook_estado = estado;
}

/* ---------- o passo canonico ---------- */

int mt_passo(MaquinaTuring *mt)
{
    if (mt->estado == mt->q_aceita || mt->estado == mt->q_rejeita) return 1;

    mt->u_pos_antes = mt->cabecote;
    mt->u_le        = mt->fita[mt->cabecote];
    mt->u_escreve   = S_KEEP;
    mt->u_move      = 0;
    mt->u_destino   = mt->estado;
    mt->u_hook      = 0;

    /* macro-passo declarado */
    if (mt->hook && mt->estado == mt->hook_estado) {
        mt->u_hook = 1;
        mt->passos++;
        if (mt->hook(mt)) {
            mt->estado = mt->q_rejeita;
            mt->u_destino = mt->estado;
            return 1;
        }
        if (mt->cabecote < 0 || mt->cabecote >= TAPE_SIZE) {
            mt->overflow = 1;
            mt->estado = mt->q_rejeita;
            mt->u_destino = mt->estado;
            return 1;
        }
        mt->u_destino = mt->estado;
        mt->u_move = (int8_t)(mt->cabecote - mt->u_pos_antes);
        return 0;
    }

    const Transicao *t = busca(mt, mt->fita[mt->cabecote]);
    if (!t) {                                  /* delta parcial */
        mt->estado = mt->q_rejeita;
        mt->u_destino = mt->estado;
        return 1;
    }

    if (t->escreve != S_KEEP) mt->fita[mt->cabecote] = t->escreve;
    mt->u_escreve = t->escreve;
    mt->u_move    = t->move;

    mt->cabecote += t->move;
    mt->estado    = t->destino;
    mt->u_destino = t->destino;
    mt->passos++;

    if (mt->cabecote < 0 || mt->cabecote >= TAPE_SIZE) {
        mt->overflow = 1;
        mt->estado = mt->q_rejeita;
        mt->u_destino = mt->estado;
        return 1;
    }
    return 0;
}

/* ---------- execucao sem traco ---------- */

MT_Resultado mt_executar(MaquinaTuring *mt, unsigned long limite)
{
    while (!mt_passo(mt))
        if (mt->passos >= limite) return MT_LIMITE;
    if (mt->overflow) return MT_LIMITE;
    return (mt->estado == mt->q_aceita) ? MT_ACEITA : MT_REJEITA;
}

/* ---------- renderizacao de simbolos e da fita ---------- */

const char *mt_rotulo(uint16_t s, char *buf, size_t n)
{
    switch (s) {
    case S_BRANCO: return "_";
    case MK_SOH:   return "[S]";
    case MK_LEN:   return "[L]";
    case MK_PAY:   return "[P]";
    case MK_CRC:   return "[C]";
    case MK_EOT:   return "[E]";
    case S_KEEP:   return "=";
    case S_ANY:    return "*";
    default: snprintf(buf, n, "%02X", s); return buf;
    }
}

void mt_fita_str(const MaquinaTuring *mt, char *out, size_t n)
{
    char r[8];
    int hi = -1;
    size_t k = 0;

    for (int i = 0; i < TAPE_SIZE; i++)
        if (mt->fita[i] != S_BRANCO) hi = i;
    if (hi < 0) hi = 0;
    if (hi < TAPE_SIZE - 1) hi++;              /* mostra uma celula branca */

    out[0] = '\0';
    for (int i = 0; i <= hi && k + 8 < n; i++)
        k += (size_t)snprintf(out + k, n - k, "%s%s",
                              i ? " " : "", mt_rotulo(mt->fita[i], r, sizeof r));
}

void mt_imprimir_fita(const MaquinaTuring *mt)
{
    char fita[1200];
    mt_fita_str(mt, fita, sizeof fita);
    printf("| %s |\n", fita);
}

/* ---------- execucao com traco ---------- */

extern const char *maquina_uart_nome_estado(int e);

static void linha(const MaquinaTuring *mt)
{
    char b[8], e[8], fita[1200];
    mt_fita_str(mt, fita, sizeof fita);

    printf("%5lu  %-11s %-5s %-6s %-5s %3d  %s\n",
           mt->passos,
           maquina_uart_nome_estado(mt->estado),
           mt_rotulo(mt->u_le, b, sizeof b),
           mt_rotulo(mt->u_escreve, e, sizeof e),
           mt->u_hook ? "macro"
                      : mt->u_move > 0 ? "dir"
                      : mt->u_move < 0 ? "esq" : "para",
           mt->cabecote, fita);
}

MT_Resultado mt_executar_traco(MaquinaTuring *mt, unsigned long limite)
{
    if (mt_traco_ativo) {
        char fita[1200];
        mt_fita_str(mt, fita, sizeof fita);
        printf("\n%5s  %-11s %-5s %-6s %-5s %3s  %s\n",
               "passo", "estado", "le", "escreve", "move", "pos", "fita");
        printf("-----  ----------- ----- ------ ----- ---  ----------------------------\n");
        printf("%5d  %-11s %-5s %-6s %-5s %3d  %s\n", 0,
               maquina_uart_nome_estado(mt->estado), "-", "-", "-",
               mt->cabecote, fita);
    }

    while (!mt_passo(mt)) {
        if (mt_traco_ativo) linha(mt);
        if (mt->passos >= limite) return MT_LIMITE;
    }
    if (mt_traco_ativo) { linha(mt); printf("\n"); }

    if (mt->overflow) return MT_LIMITE;
    return (mt->estado == mt->q_aceita) ? MT_ACEITA : MT_REJEITA;
}