/* One-shot PID 1 for the virt service exercise, not a general-purpose init. */
#include <errno.h>
#include <stdio.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    if (getpid() != 1)
        return 1;

    puts("/init: starting /sample");
    fflush(stdout);
    pid_t child = fork();
    if (child == 0) {
        execl("/sample", "/sample", (char *)NULL);
        perror("exec /sample");
        _exit(127);
    }
    if (child < 0) {
        perror("fork");
    } else {
        int status;
        pid_t ret;
        do {
            ret = waitpid(child, &status, 0);
        } while (ret == -1 && errno == EINTR);
        if (ret < 0)
            perror("waitpid");
        else if (WIFEXITED(status))
            printf("/init: sample exit=%d\n", WEXITSTATUS(status));
        else if (WIFSIGNALED(status))
            printf("/init: sample signal=%d\n", WTERMSIG(status));
    }
    fflush(stdout);
    reboot(RB_POWER_OFF);
    perror("poweroff");
    for (;;)
        pause();
}
