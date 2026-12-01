#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#define SOH  0x01
#define EOT  0x04
#define CRC_POLY 0x07

/* Marcadores auxiliares da fita (fora do alfabeto de entrada) */
#define MK_LEN   '#'   /* marca unária do comprimento */
#define MK_PAY   'x'   /* byte de payload já contado */
#define MK_SEP   '|'   /* separador frame | região de trabalho */
#define MK_CRC   'c'   /* acumulador de CRC em construção */

#endif