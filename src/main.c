#include <stdio.h>
#include <string.h>
#include "mt.h"
#include "protocolo.h"

void maquina_uart_monta(void);
const Transicao *maquina_uart_delta(void);
int maquina_uart_n_delta(void);
int maquina_uart_q0(void), maquina_uart_q_aceita(void), maquina_uart_q_rejeita(void);
int maquina_uart_q_prep(void);
MT_Hook maquina_uart_hook(void);
unsigned char crc8(const unsigned char *d, int n);

#define BUF 300
static int falhas;

static MT_Resultado executar(const uint16_t *f, int n)
{
    MaquinaTuring mt;
    maquina_uart_monta();
    if (mt_inicializar(&mt, maquina_uart_delta(), maquina_uart_n_delta(),
                       maquina_uart_q0(), maquina_uart_q_aceita(),
                       maquina_uart_q_rejeita(), f, (size_t)n) != 0)
        return MT_LIMITE;
    mt_instalar_hook(&mt, maquina_uart_hook(), maquina_uart_q_prep());
    return mt_executar_traco(&mt, 200000);
}

static void relatar(const char *nome, MT_Resultado r, int esperado)
{
    const char *obt = (r == MT_ACEITA) ? "aceita"
                    : (r == MT_REJEITA) ? "rejeita" : "limite";
    int ok = ((esperado ? MT_ACEITA : MT_REJEITA) == r);
    if (!ok) falhas++;
    printf("%-28s %-8s %-8s %s\n", nome,
           esperado ? "aceita" : "rejeita", obt, ok ? "OK" : "FALHA");
}

static void testar(const char *nome, const char *p, int len_dec, int crc_f, int esp)
{
    uint16_t f[BUF];
    int n = (int)strlen(p);
    f[0] = SOH;
    f[1] = (uint16_t)len_dec;
    for (int i = 0; i < n; i++) f[2 + i] = (uint8_t)p[i];
    f[2 + n] = (uint16_t)(crc_f >= 0 ? crc_f : crc8((const unsigned char *)p, n));
    f[3 + n] = EOT;
    relatar(nome, executar(f, n + 4), esp);
}

extern int mt_traco_ativo;
/*
int main(void)
{
    printf("%-28s %-8s %-8s %s\n", "CASO", "ESPERA", "OBTEVE", "RESULTADO");
    printf("--------------------------------------------------------\n");

    testar("valido LEN=3 ABC",  "ABC", 3, -1,   1);
    testar("CRC incorreto",     "ABC", 3, 0x00, 0);
    testar("LEN=5, payload 3",  "ABC", 5, -1,   0);
    testar("LEN=2, payload 3",  "ABC", 2, -1,   0);

    uint16_t f[] = { 0x02, 0x03, 'A', 'B', 'C',
                     (uint16_t)crc8((const unsigned char *)"ABC", 3), 0x04 };
    relatar("sem SOH", executar(f, 7), 0);

    testar("payload vazio LEN=0", "",  0, -1, 1);
    testar("payload 1 byte",      "Z", 1, -1, 1);

    printf("--------------------------------------------------------\n");
    printf("%s\n", falhas ? "FALHAS PRESENTES" : "todos os casos passaram");
    return falhas != 0;
}
*/
int main(void)
{
    printf("%-28s %-8s %-8s %s\n", "CASO", "ESPERA", "OBTEVE", "RESULTADO");
    printf("--------------------------------------------------------\n");

    mt_traco_ativo = 1;                                  /* <-- liga aqui */
    testar("valido LEN=3 ABC",  "ABC", 3, -1,   1);
    mt_traco_ativo = 0;                                  /* <-- desliga aqui */

    testar("CRC incorreto",     "ABC", 3, 0x00, 0);
    testar("LEN=5, payload 3",  "ABC", 5, -1,   0);
    testar("LEN=2, payload 3",  "ABC", 2, -1,   0);

    uint16_t f[] = { 0x02, 0x03, 'A', 'B', 'C',
                     (uint16_t)crc8((const unsigned char *)"ABC", 3), 0x04 };
    relatar("sem SOH", executar(f, 7), 0);

    testar("payload vazio LEN=0", "",  0, -1, 1);
    testar("payload 1 byte",      "Z", 1, -1, 1);

    printf("--------------------------------------------------------\n");
    printf("%s\n", falhas ? "FALHAS PRESENTES" : "todos os casos passaram");
    return falhas != 0;
}