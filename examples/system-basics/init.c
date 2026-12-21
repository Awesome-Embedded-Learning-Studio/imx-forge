/* The only userspace program in the first ARM32 initramfs. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/reboot.h>
#include <unistd.h>

static int light_on(unsigned int sample)
{
    return sample < 100;
}

int main(int argc, char **argv)
{
    if (getpid() != 1) {
        fputs("Run this program as /init in the course VM.\n", stderr);
        return 1;
    }

    char *end = NULL;
    const char *text = argc > 1 ? argv[1] : "99";
    unsigned long sample = strtoul(text, &end, 10);
    if (argc > 2 || end == text || *end != '\0' || sample > 65535)
        printf("/init: expected one sample from 0 to 65535\n");
    else
        printf("/init: pid=%ld sample=%lu light=%s\n", (long)getpid(),
               sample, light_on(sample) ? "on" : "off");

    fflush(stdout);
    reboot(RB_POWER_OFF);
    perror("poweroff");
    for (;;)
        pause();
}
