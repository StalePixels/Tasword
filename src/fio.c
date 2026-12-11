/* The file open for reading (original file 15): its handle and the byte
 * reader through FILEBUF, shared by the file screens (bank files) and data
 * merge (bank prt). */
#include <arch/zxn/esxdos.h>
#include "tw.h"

uint8_t tw_fh;
uint16_t tw_fbix;

/* 0x69FA: the next byte of the file through FILEBUF; a short read puts 0x1A
 * after the data. Returns 1 with the byte. A read error reads as the end of
 * the file. */
uint8_t tw_fgetc(uint8_t *a)
{
    if (tw_fbix == 512) {
        uint16_t n;
        key_noscan = 1;
        n = esx_f_read(tw_fh, FILEBUF, 512);
        key_noscan = 0;
        if (n > 512)
            n = 0;
        if (n < 512)
            FILEBUF[n] = 0x1A;
        tw_fbix = 0;
    }
    *a = FILEBUF[tw_fbix++];
    return 1;
}

/* 0x6A79 */
void tw_fclose(void)
{
    key_noscan = 1;
    esx_f_close(tw_fh);
    key_noscan = 0;
}
