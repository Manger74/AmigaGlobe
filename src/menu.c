/* Amiga Globe 0.83 - Startmenue fuer die Bootdiskette (GCC) */
#include <exec/types.h>
#include <exec/execbase.h>
#include <stdio.h>

#ifndef AFF_FPU40
#define AFF_FPU40 (1<<6)                /* 68040/68060: FPU auf dem Chip */
#endif
#ifndef AFF_060
#define AFF_060   (1<<7)
#endif

#include <stdlib.h>
#include <proto/exec.h>
#include <proto/dos.h>

static char *prog[] = { "SYS:globe", "SYS:globe_fpu" };
static char *desc[] = {
    "Vollbild (AGA: 256 Farben)  68020",
    "Vollbild (AGA: 256 Farben)  68020+ mit FPU" };

int main(void)
{
    char buf[16];
    int n, fpu, c020;
    UWORD f = SysBase->AttnFlags;
    char *cpu, *fpuName;

    c020 = (f & AFF_68020) != 0;
    fpu = (f & AFF_68020) && (f & (AFF_68881 | AFF_68882 | AFF_FPU40));
    cpu = f & AFF_060 ? "68060" : f & AFF_68040 ? "68040" : f & AFF_68030 ? "68030" :
          f & AFF_68020 ? "68020" : f & AFF_68010 ? "68010" : "68000";
    fpuName = !fpu ? "keine" : f & AFF_FPU40 ? (f & AFF_060 ? "68060" : "68040") :
              f & AFF_68882 ? "68882" : "68881";

    for (;;) {
        printf("\n   Amiga Globe 0.83  -  Gerald Riedhofer\n\n");
        for (n = 0; n < 2; n++)
            printf("   %d  %s%s\n", n + 1, desc[n],
                   ((n == 1 && !fpu) || !c020) ? "   (nicht verfuegbar)" : "");
        printf("\n   0  Ende\n\n   CPU: %s, FPU: %s\n\n   Auswahl: ", cpu, fpuName);
        fflush(stdout);

        if (fgets(buf, sizeof buf, stdin) == NULL) break;
        n = atoi(buf);
        if (n == 0) break;
        if (n < 1 || n > 2) continue;
        if (!c020) {
            printf("\n   Amiga Globe braucht 68020 oder besser.\n");
            continue;
        }
        if (n == 2 && !fpu) {
            printf("\n   Diese Version braucht 68020+ mit FPU.\n");
            continue;
        }
        Execute((STRPTR)prog[n - 1], 0, Output());
    }
    return 0;
}
