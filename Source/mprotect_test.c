#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

static int
bad(int r)
{
  return r == -1;
}

int
main(void)
{
  char *guard, *p, *q;
  int pid, ok, r, fd, n;

  guard = sbrk(0) - 2 * 4096;

  p = sbrk(4096);
  if(p == (char*)-1){
    printf(1, "sbrk failed\n");
    exit();
  }

  p[0] = 'A';
  printf(1, "write before protect: ok\n");

  if(mprotect(p, 4096, PROT_READ) != 0){
    printf(1, "mprotect PROT_READ failed\n");
    exit();
  }

  printf(1, "read after protect: %c\n", p[0]);
  fd = open("mp_input", O_CREATE | O_WRONLY);
if(fd < 0){
  printf(1, "file creation failed\n");
  exit();
}

write(fd, "Z", 1);
close(fd);

fd = open("mp_input", O_RDONLY);
if(fd < 0){
  printf(1, "file open failed\n");
  exit();
}

n = read(fd, p, 1);
printf(1, "read into read-only page: %d (expected -1)\n", n);
printf(1, "read-only page unchanged: %s\n",
       p[0] == 'A' ? "ok" : "WRONG");

close(fd);

  pid = fork();
  if(pid < 0){
    printf(1, "fork failed\n");
    exit();
  }

  if(pid == 0){
    p[0] = 'B';
    printf(1, "NOT KILLED\n");
    exit();
  }

  wait();
  printf(1, "child was killed by the kernel (expected, NOT KILLED not printed)\n");

  if(mprotect(p, 4096, PROT_READ | PROT_WRITE) != 0){
    printf(1, "mprotect PROT_WRITE failed\n");
    exit();
  }

  p[0] = 'C';
  printf(1, "write after PROT_WRITE: %s\n", p[0] == 'C' ? "ok" : "WRONG");

  q = sbrk(4096);
  if(q == (char*)-1){
    printf(1, "sbrk failed\n");
    exit();
  }

  ok = 1;
  ok &= bad(mprotect(q + 1, 4096, PROT_READ));
  ok &= bad(mprotect(q, 0, PROT_READ));
  ok &= bad(mprotect(q, -4096, PROT_READ));
  ok &= bad(mprotect((void*)0xFFFFF000, 8192, PROT_READ));
  ok &= bad(mprotect(q + 4096, 4096, PROT_READ));
  ok &= bad(mprotect(guard, 4096, PROT_READ));
  ok &= bad(mprotect(q, 4096, PROT_WRITE));
  ok &= bad(mprotect(q, 4096, 0));

  q[0] = 'D';
  printf(1, "invalid arguments: %s\n", ok ? "all returned -1 (expected)" : "WRONG");

  q = sbrk(4096);
  if(q == (char*)-1){
    printf(1, "sbrk failed\n");
    exit();
  }

  q[0] = 'E';
  r = mprotect(q, 8192, PROT_READ);
  q[1] = 'F';

  printf(1, "two-page protection: %d (expected -1)\n", r);
  printf(1, "first page unchanged, write still works: %s\n",
         q[1] == 'F' ? "ok" : "WRONG");

  exit();
}
