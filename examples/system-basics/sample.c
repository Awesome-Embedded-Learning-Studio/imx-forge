#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("/sample: pid=%ld parent=%ld\n", (long)getpid(), (long)getppid());
    return 0;
}
