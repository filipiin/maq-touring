#include "protocolo.h"

/*
 * CRC-8/ATM: polinomio 0x07, inicializacao 0x00,
 * sem reflexao, sem XOR final.  Equivale ao CRC-8/SMBUS.
 */
unsigned char crc8(const unsigned char *dados, int n)
{
    unsigned char crc = 0x00;

    for (int i = 0; i < n; i++) {
        crc ^= dados[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 0x80)
                crc = (unsigned char)((crc << 1) ^ CRC_POLY);
            else
                crc = (unsigned char)(crc << 1);
        }
    }
    return crc;
}