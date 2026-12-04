// Lab 5 exercise: myinit also powers off when asked. BusyBox's poweroff asks
// PID 1 with SIGUSR2; the handler sets a flag, and wait() returns early.
#include <signal.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>

static volatile sig_atomic_t poweroff_requested = 0;

static void on_sigusr2(int)
{
    poweroff_requested = 1;
}

static pid_t start(const char* const argv[])
{
    pid_t pid = fork();
    if (pid == 0) {
        execv(argv[0], const_cast<char* const*>(argv));
        perror("execv");
        _exit(127);
    }
    return pid;
}

int main()
{
    printf("myinit: I am PID %d\n", getpid());
    struct sigaction sa = {};
    sa.sa_handler = on_sigusr2;             // no SA_RESTART: wait() returns -1, EINTR
    sigaction(SIGUSR2, &sa, nullptr);
    mount("proc", "/proc", "proc", 0, nullptr);
    mount("sysfs", "/sys", "sysfs", 0, nullptr);
    mount("devtmpfs", "/dev", "devtmpfs", 0, nullptr);
    mount("lab", "/lab", "9p", 0, "trans=virtio,version=9p2000.L");

    const char* install[] = {"/bin/busybox", "--install", "-s", "/bin", nullptr};
    waitpid(start(install), nullptr, 0);

    const char* shell[] = {"/bin/sh", nullptr};
    pid_t sh = start(shell);
    printf("myinit: started a shell as PID %d; exit it to power off\n", sh);

    for (;;) {                              // init's last job: reap the dead
        int status;
        pid_t pid = wait(&status);
        if (pid == sh || poweroff_requested)
            break;
        if (pid > 0)
            printf("myinit: reaped PID %d, an orphan I adopted\n", pid);
    }
    printf(poweroff_requested ? "myinit: poweroff requested\n" : "myinit: the shell exited; powering off\n");
    sync();
    reboot(RB_POWER_OFF);
}
