/**
 * @file syscalls.c
 * @brief Minimal newlib system calls for the GCC build; stdout goes to RTT channel 0.
 */
#include <errno.h>
#include <sys/stat.h>
#include "SEGGER_RTT.h"

int _write(int fd, const char *buf, int len)
{
    (void)fd;
    return (int)SEGGER_RTT_Write(0, buf, (unsigned)len);
}

int _read(int fd, char *buf, int len)
{
    (void)fd;
    (void)buf;
    (void)len;
    errno = ENOSYS;
    return -1;
}

int _close(int fd)
{
    (void)fd;
    return -1;
}

int _lseek(int fd, int offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    return 0;
}
