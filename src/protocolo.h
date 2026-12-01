#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#define SOH  0x01
#define EOT  0x04
#define CRC_POLY 0x07

#define S_BRANCO 0x100u
#define S_ANY    0xFFFFu   /* coringa */
#define S_KEEP   0xFFFEu   /* nao escreve, mantem o lido */

#define MK_SOH   0x101u
#define MK_LEN   0x102u
#define MK_PAY   0x103u
#define MK_CRC   0x104u
#define MK_EOT   0x105u

#endif