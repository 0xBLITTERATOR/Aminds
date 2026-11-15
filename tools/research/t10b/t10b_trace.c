/*
 * t10b_trace.c - research t10b: run a program under ptrace; between its first and second SIGSTOP, single-step it and write every
 * program counter (one 64-bit little-endian word each) to <out>. Only the traced thread; the program is single-threaded.
 * usage: t10b_trace <out> <program> [args...]
 */
#include <elf.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/uio.h>
#include <asm/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    pid_t pid;
    int st, phase = 0;
    FILE *out;
    uint64_t n = 0u;

    if (argc < 3) { fprintf(stderr, "usage: %s <out> <program> [args...]\n", argv[0]); return 2; }
    out = fopen(argv[1], "wb");
    if (out == NULL) { return 2; }
    pid = fork();
    if (pid == 0) { ptrace(PTRACE_TRACEME, 0, NULL, NULL); execv(argv[2], &argv[2]); _exit(127); }
    waitpid(pid, &st, 0);                                  /* the exec stop */
    ptrace(PTRACE_CONT, pid, NULL, NULL);
    for (;;) {
        if (waitpid(pid, &st, 0) < 0 || WIFEXITED(st) || WIFSIGNALED(st)) { break; }
        if (WIFSTOPPED(st) && WSTOPSIG(st) == SIGSTOP) {
            phase++;
            if (phase == 2) { ptrace(PTRACE_CONT, pid, NULL, NULL); continue; }
        }
        if (phase == 1) {
            struct user_pt_regs r; struct iovec io = { &r, sizeof r };
            if (WIFSTOPPED(st) && WSTOPSIG(st) != SIGTRAP && WSTOPSIG(st) != SIGSTOP) { ptrace(PTRACE_CONT, pid, NULL, (void *)(long)WSTOPSIG(st)); continue; }
            ptrace(PTRACE_GETREGSET, pid, (void *)NT_PRSTATUS, &io);
            fwrite(&r.pc, sizeof r.pc, 1, out); n++;
            ptrace(PTRACE_SINGLESTEP, pid, NULL, NULL);
        } else {
            int sig = (WIFSTOPPED(st) && WSTOPSIG(st) != SIGSTOP && WSTOPSIG(st) != SIGTRAP) ? WSTOPSIG(st) : 0;
            ptrace(PTRACE_CONT, pid, NULL, (void *)(long)sig);
        }
    }
    fclose(out);
    fprintf(stderr, "t10b_trace: %llu instructions traced\n", (unsigned long long)n);
    return 0;
}
