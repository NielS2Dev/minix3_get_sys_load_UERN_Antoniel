#include <sys/cdefs.h>
#include "namespace.h"
#include <lib.h>
#include <unistd.h>
#include <string.h>

double get_sys_load(void)
{
  message m;
  int res;

  memset(&m, 0, sizeof(m));
  res = _syscall(PM_PROC_NR, PM_GET_SYS_LOAD, &m);
  if (res < 0)
    return -1.0;
  return (double)res / 100.0;
}
