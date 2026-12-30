#define _GNU_SOURCE
/*
 * nx_compat.c: Nintendo Switch homebrew (libnx): what the POSIX code of a game takes for granted and Horizon does not do.
 * Linked with -Wl,--wrap=rename,--wrap=pthread_create.
 *
 *  - rename() onto a file that is there fails on the SD card; games replace their saves that way.
 *  - A thread made without a stack size gets 128 KB, and every thread starts on the creator's core, where threads of
 *    the same priority do not take turns by themselves. Here they get 1 MB and the three cores by turns.
 *  - Nobody sees stderr: it goes to log.txt beside the program.
 */
#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <switch.h>

int __real_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to)
{
    char old[1024];
    struct stat a, b;
    if (stat(from, &a) || stat(to, &b) || !S_ISREG(b.st_mode) || !strcmp(from, to))
        return __real_rename(from, to);
    /* the old file steps aside until the new one is in place, so a failure loses neither */
    if (snprintf(old, sizeof old, "%s.old~", to) >= (int)sizeof old) {
        errno = ENAMETOOLONG;
        return -1;
    }
    remove(old);
    if (__real_rename(to, old))
        return -1;
    if (__real_rename(from, to)) {
        int e = errno;
        __real_rename(old, to);
        errno = e;
        return -1;
    }
    remove(old);
    return 0;
}

typedef struct { void *(*run)(void *); void *arg; int core; } Start;
static void *thread_start(void *p)
{
    Start s = *(Start *)p;
    free(p);
    svcSetThreadCoreMask(CUR_THREAD_HANDLE, s.core, 7);
    return s.run(s.arg);
}

int __real_pthread_create(pthread_t *t, const pthread_attr_t *attr, void *(*run)(void *), void *arg);
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *attr, void *(*run)(void *), void *arg)
{
    static int turn;
    pthread_attr_t a;
    size_t size = 0;
    int r;
    Start *s = malloc(sizeof *s);
    if (!s)
        return EAGAIN;
    s->run = run;
    s->arg = arg;
    s->core = 1 + (__atomic_fetch_add(&turn, 1, __ATOMIC_RELAXED) & 1);     /* the main thread has core 0 */
    if (attr)
        a = *attr;
    else
        pthread_attr_init(&a);
    pthread_attr_getstacksize(&a, &size);
    if (size < 0x100000)
        pthread_attr_setstacksize(&a, 0x100000);
    r = __real_pthread_create(t, &a, thread_start, s);
    if (r)
        free(s);
    return r;
}

__attribute__((constructor)) static void log_open(void)
{
    if (freopen("log.txt", "w", stderr))
        setvbuf(stderr, NULL, _IOLBF, 1024);
    dup2(fileno(stderr), STDOUT_FILENO);
    setvbuf(stdout, NULL, _IOLBF, 1024);
}

/* Declared by newlib, made by nobody. */
#include <signal.h>
#include <time.h>

__attribute__((weak)) long sysconf(int name)
{
    if (name == _SC_NPROCESSORS_ONLN || name == _SC_NPROCESSORS_CONF)
        return 3;                       /* the cores a program gets */
    if (name == _SC_PAGESIZE)
        return 0x1000;
    errno = EINVAL;
    return -1;
}

__attribute__((weak)) int timespec_get(struct timespec *t, int base)
{
    return clock_gettime(CLOCK_REALTIME, t) == 0 ? base : 0;
}

__attribute__((weak)) int pthread_sigmask(int how, const sigset_t *set, sigset_t *old)
{
    (void)how;
    (void)set;
    (void)old;
    return 0;
}

/* there is one process */
__attribute__((weak)) int pipe(int fd[2])
{
    (void)fd;
    errno = ENOSYS;
    return -1;
}

__attribute__((weak)) int posix_spawn(pid_t *pid, const char *path, const void *actions, const void *attr, char *const argv[], char *const envp[])
{
    (void)pid; (void)path; (void)actions; (void)attr; (void)argv; (void)envp;
    return ENOSYS;
}
