// myinit: PID 1, written in C++. Boot it with:  ~/os/lab/setup/run.sh rdinit=/myinit
// It does init's three jobs: set the system up, start the first program (a
// shell), and reap every process that dies, including orphans it adopts.
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdio>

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
        if (pid == sh)
            break;
        if (pid > 0)
            printf("myinit: reaped PID %d, an orphan I adopted\n", pid);
    }
    printf("myinit: the shell exited; powering off\n");
    sync();
    reboot(RB_POWER_OFF);
}
