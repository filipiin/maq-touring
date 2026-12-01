#include "mt.h"
#include "protocolo.h"
#include <stdio.h>

enum { Q0 = 0, Q_SKIP, Q_PREP, Q_ITER0 = 10,
       Q_ACEITA = 400, Q_REJEITA = 401 };
#define Q_ITER(v) (Q_ITER0 + (v))

#define TAB_MAX 1024
static Transicao tab[TAB_MAX];
static int ntab;

static void add(int o, uint16_t le, int d, uint16_t es, int8_t mv)
{
    if (ntab >= TAB_MAX) return;
    tab[ntab] = (Transicao){ o, le, d, es, mv };
    ntab++;
}

/* CRC-8/ATM de um passo: absorve um byte no acumulador */
static uint8_t crc8_passo(uint8_t crc, uint8_t b, int mostrar)
{
    crc ^= b;
    for (int i = 0; i < 8; i++) {
        int msb = (crc & 0x80) != 0;
        crc = msb ? (uint8_t)((crc << 1) ^ CRC_POLY)
                  : (uint8_t)(crc << 1);
        if (mostrar)
            printf("           bit %d  MSB=%d  crc=%02X%s\n",
                   i, msb, crc, msb ? "  (xor 0x07)" : "");
    }
    return crc;
}

/*
 * Q_PREP — macro-passo declarado.
 * Pre : cabecote no EOT (ultimo byte nao branco do frame).
 * Faz : marca EOT e a celula do CRC; le LEN; calcula o CRC sobre o
 *       payload AINDA CRU; compara; posiciona o cabecote no primeiro
 *       byte do payload e entra em Q_ITER(LEN).
 */
static int fase_prep(MaquinaTuring *mt)
{
    int p_eot = mt->cabecote;
    if (mt->fita[p_eot] != EOT) return 1;
    mt->fita[p_eot] = MK_EOT;

    int p_crc = p_eot - 1;
    if (p_crc < 2) return 1;
    uint8_t crc_rec = (uint8_t)mt->fita[p_crc];
    mt->fita[p_crc] = MK_CRC;

    int len = (int)mt->fita[1];

    uint8_t acc = 0x00;
    for (int i = 2; i < p_crc; i++) {
        uint8_t byte = (uint8_t)mt->fita[i];
        if (mt_traco_ativo)
            printf("       absorve %02X  crc antes=%02X\n", byte, acc);
        acc = crc8_passo(acc, byte, mt_traco_ativo);
    }
    if (mt_traco_ativo)
        printf("       crc calculado=%02X  recebido=%02X  %s\n\n",
               acc, crc_rec, acc == crc_rec ? "confere" : "DIVERGE");
    if (acc != crc_rec) { mt->estado = mt->q_rejeita; return 1; }

    mt->cabecote = 2;
    mt->estado = Q_ITER(len);
    return 0;
}
void maquina_uart_monta(void)
{
    ntab = 0;

    add(Q0,     SOH,      Q_SKIP, MK_SOH,  +1);
    add(Q_SKIP, S_BRANCO, Q_PREP, S_KEEP,  -1);   /* achou o fim do frame */
    add(Q_SKIP, S_ANY,    Q_SKIP, S_KEEP,  +1);

    for (uint16_t v = 1; v <= 255; v++) {
        add(Q_ITER(v), MK_CRC, Q_REJEITA,  S_KEEP, 0);   /* payload acabou: LEN grande */
        add(Q_ITER(v), S_ANY,  Q_ITER(v-1), MK_PAY, +1);
    }
    add(Q_ITER(0), MK_CRC, Q_ACEITA, S_KEEP, 0);         /* exato */
    add(Q_ITER(0), S_ANY,  Q_REJEITA, S_KEEP, 0);        /* sobrou byte: LEN pequeno */
}

const char *maquina_uart_nome_estado(int e)
{
    static char buf[24];
    if (e == Q0)      return "Q0";
    if (e == Q_SKIP)  return "Q_SKIP";
    if (e == Q_PREP)  return "Q_PREP";
    if (e >= Q_ITER0 && e <= Q_ITER0 + 255) {
        snprintf(buf, sizeof buf, "Q_ITER_%d", e - Q_ITER0);
        return buf;
    }
    if (e == Q_ACEITA)  return "Q_ACEITA";
    if (e == Q_REJEITA) return "Q_REJEITA";
    snprintf(buf, sizeof buf, "Q_%d", e);
    return buf;
}

const Transicao *maquina_uart_delta(void) { return tab; }
int maquina_uart_n_delta(void)  { return ntab; }
int maquina_uart_q0(void)       { return Q0; }
int maquina_uart_q_aceita(void) { return Q_ACEITA; }
int maquina_uart_q_rejeita(void){ return Q_REJEITA; }
int maquina_uart_q_prep(void)   { return Q_PREP; }
MT_Hook maquina_uart_hook(void) { return fase_prep; }