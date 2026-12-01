#ifndef MT_H
#define MT_H
#include <stddef.h>
#include <stdint.h>

#define TAPE_SIZE 768

typedef enum { MT_ACEITA, MT_REJEITA, MT_LIMITE } MT_Resultado;

typedef struct {
    int      origem;
    uint16_t le;        /* S_ANY = coringa */
    int      destino;
    uint16_t escreve;   /* S_KEEP = nao escreve */
    int8_t   move;
} Transicao;

typedef struct MaquinaTuring MaquinaTuring;
typedef int (*MT_Hook)(MaquinaTuring *mt);

struct MaquinaTuring {
    uint16_t         fita[TAPE_SIZE];
    int              cabecote;
    int              estado, q_aceita, q_rejeita;
    const Transicao *delta;
    int              n_delta;
    unsigned long    passos;
    int              overflow;
    MT_Hook          hook;
    int              hook_estado;

    /* instrumentacao do ultimo passo, para o traco */
    uint16_t u_le;
    uint16_t u_escreve;
    int8_t   u_move;
    int      u_destino;
    int      u_hook;
    int      u_pos_antes;
};

int          mt_inicializar(MaquinaTuring *mt, const Transicao *delta, int n,
                            int q0, int qa, int qr,
                            const uint16_t *entrada, size_t len);
int          mt_passo(MaquinaTuring *mt);
MT_Resultado mt_executar(MaquinaTuring *mt, unsigned long limite);
MT_Resultado mt_executar_traco(MaquinaTuring *mt, unsigned long limite);
void         mt_instalar_hook(MaquinaTuring *mt, MT_Hook h, int estado);
void         mt_fita_str(const MaquinaTuring *mt, char *out, size_t n);
void         mt_imprimir_fita(const MaquinaTuring *mt);

extern int mt_traco_ativo;

#endif