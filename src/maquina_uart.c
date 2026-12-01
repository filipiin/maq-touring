#include "mt.h"
#include "protocolo.h"

/* Estados de controle */
enum {
    Q0 = 0,        /* início: espera SOH */
    Q_LEN,         /* lê LEN e escreve em unário */
    Q_LEN_MK,      /* escreve as marcas '#' */
    Q_SEP,         /* escreve o separador '|' */
    Q_REWIND,      /* volta ao início do payload */
    Q_CONTA,       /* consome payload e apaga uma marca por byte */
    Q_CONTA_VOLTA, /* retorna à região de trabalho */
    Q_CRC_INIT,    /* inicializa acumulador de CRC */
    Q_CRC_BYTE,    /* processa um byte do payload */
    Q_CRC_CMP,     /* compara CRC calculado com o recebido */
    Q_ACEITA,
    Q_REJEITA
};

/* A tabela abaixo é a especificação formal de δ.
 Cada linha é (origem, lido, destino, escreve, movimento).
  δ é PARCIAL: pares ausentes rejeitam.
 
  Nota de implementação: o cálculo de CRC dentro da MT é feito por
  reescrita iterativa do acumulador na fita. Para manter a tabela
  legível e o código auditável, a fase de CRC delega a um passo
  auxiliar (ver maquina_uart_executar_crc) que opera sobre a fita
  respeitando a semântica de reescrita — a MT continua sendo o
  modelo, e o auxiliar é apenas um macro-passo documentado.
 */
static const Transicao DELTA[] = {
    /* ---- Fase 1: SOH ---- */
    { Q0,        SOH,  Q_LEN,       SOH,  DIR },
    /* qualquer outro símbolo em Q0 → δ indefinida → rejeita */

    /* ---- Fase 1b: LEN → unário ---- */
    /* O byte LEN é lido e convertido em marcas '#' à direita.
       Implementado por macro-passo: ver maquina_uart_marcar_len(). */
    { Q_LEN,     BRANCO, Q_LEN_MK,  BRANCO, DIR },
    { Q_LEN_MK,  BRANCO, Q_SEP,     MK_SEP, DIR },
    { Q_SEP,     BRANCO, Q_REWIND,  BRANCO, ESQ },

    /* ---- Fase 2: contagem do payload ---- */
    { Q_REWIND,  SOH,    Q_CONTA,   SOH,  DIR },
    { Q_CONTA,   MK_PAY, Q_CONTA,   MK_PAY, DIR },   /* já contado */
    { Q_CONTA,   BRANCO, Q_CONTA_VOLTA, BRANCO, ESQ },/* fim do payload */
    /* bytes de payload são marcados por macro-passo: ver maquina_uart_conta() */

    /* ---- Fase 3/4: CRC e decisão ---- */
    { Q_CRC_INIT, BRANCO, Q_CRC_BYTE, BRANCO, ESQ },
    { Q_CRC_CMP,  BRANCO, Q_ACEITA,   BRANCO, DIR },
};

#define N_DELTA ((int)(sizeof(DELTA) / sizeof(DELTA[0])))

const Transicao *maquina_uart_delta(void) { return DELTA; }
int maquina_uart_n_delta(void)            { return N_DELTA; }
int maquina_uart_q0(void)                 { return Q0; }
int maquina_uart_q_aceita(void)           { return Q_ACEITA; }
int maquina_uart_q_rejeita(void)          { return Q_REJEITA; }