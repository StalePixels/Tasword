/* TASWORD: Tasword +3 for the ZX Spectrum Next. */
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include "mem/mem.h"
#include "tw.h"

void *boot_main(void);
void *ed_main(void);

/* The dot command's error when NextZXOS has too few free RAM pages: the
 * last character has bit 7 set. */
static const char no_ram[] = "Not enough free RA\xCD";

/* The file named on the command line, .TASWORD NAME: z88dk's dot command
 * start-up gives it as argv[1] in the dot command's DivMMC memory, which
 * NextZXOS calls change; it is copied here at once. */
static char arg_name[PATH_BUF];
const char *tw_arg;

/* zsdcc warns that main should take no arguments (warning 323); z88dk's
 * dot command start-up passes argc and argv, so main takes them. */
#pragma save
#pragma disable_warning 323
int main(int argc, char **argv)
{
    if (argc > 1) {
        strncpy(arg_name, argv[1], NAME_MAX);
        tw_arg = arg_name;
    }
    intrinsic_di();
    if (!mem_start())
        return (int)no_ram;
    ZXN_WRITE_REG(0x07, 3);                 /* 28 MHz */
    sp_far16(boot_main, SP_BANK16(BOOT_BANK));
    sp_far16(ed_main, SP_BANK16(ED_BANK));
    mem_end();
    return 0;
}
#pragma restore
