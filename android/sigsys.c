#include <errno.h>
#include <signal.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>
#if defined(__aarch64__)
#define RG(u) ((long *)(u)->uc_mcontext.regs)
#elif defined(__arm__)
#define RG(u) ((long *)&(u)->uc_mcontext.arm_r0)
#endif
#ifdef RG
static void SG1(int s, siginfo_t *i, void *c) {
    long *a = RG((ucontext_t *)c), r;
    int e = errno;
    errno = ENOSYS;
    switch (i->si_syscall) {
    case SYS_accept:
        r = syscall(SYS_accept4, a[0], a[1], a[2], 0);
        break;
#ifdef SYS_chmod
    case SYS_chmod:
        r = syscall(SYS_fchmodat, -100, a[0], a[1]);
        break;
#endif
    default:
        r = -1;
    }
    a[0] = r < 0 ? -errno : r;
    errno = e;
}
__attribute__((constructor)) static void SG2(void) {
    struct sigaction s = {.sa_sigaction = SG1, .sa_flags = SA_SIGINFO | SA_NODEFER | SA_RESTART};
    sigaction(SIGSYS, &s, 0);
}
#endif
