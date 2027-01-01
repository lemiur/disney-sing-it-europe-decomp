/* exit.c. Prepare the argument block shared with the kernel. */
#include "exec.h"

/* Handler installed for the kernel copy system call. */
static int kCopy(void *dest, const void *source, size_t n)
{
    u_char *dst = dest;
    const u_char *src = source;
    size_t i;
    for (i = 0; i < n; ++i) {
        *dst++ = *src++;
    }
    return 0;
}

static ExecSysEntry SysEntry[] = { { SYS_COPY, kCopy } };

/* Place the file name and argument strings after sixteen pointer slots. */
static char *SetArg(const char *name, int argc, char **argv)
{
    char **slot = _kExecArg;
    char *next = (char *)(slot + EXEC_SLOTS);
    char *start = next;
    int len, i;
    setup(SysEntry[0].code, SysEntry[0].handler);
    if (argc >= EXEC_SLOTS) argc = EXEC_SLOTS - 1;
    Copy(slot++, &next, sizeof(next));
    len = strlen(name) + 1;
    Copy(next, name, len);
    next += len;
    for (i = 0; i < argc; i++) {
        Copy(slot++, &next, sizeof(next));
        len = strlen(argv[i]) + 1;
        Copy(next, argv[i], len);
        next += len;
    }
    return start;
}

/* Reinitialize the TLB before leaving the application. */
static void TerminateLibrary(void)
{
    InitTLB();
}

/* Enter a program already loaded in memory. */
int ExecPS2(void *entry, void *gp, int argc, char **argv)
{
    SetArg("", argc, argv);
    TerminateLibrary();
    return _ExecPS2(entry, gp, argc, _kExecArg + 1);
}

/* Pass a copied path and argument vector to the kernel loader. */
void LoadExecPS2(const char *name, int argc, char **argv)
{
    char *path = SetArg(name, argc, argv);
    TerminateLibrary();
    _LoadExecPS2(path, argc, _kExecArg + 1);
}

/* Return the application status to the kernel. */
void Exit(int status)
{
    TerminateLibrary();
    _Exit(status);
}

/* Start the system browser with a copied argument vector. */
void ExecOSD(int argc, char **argv)
{
    SetArg("", argc, argv);
    TerminateLibrary();
    _ExecOSD(argc, _kExecArg + 1);
}
