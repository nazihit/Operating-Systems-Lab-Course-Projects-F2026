#include "types.h"
#include "stat.h"
#include "user.h"

static void
check(int a, int b, int expected)
{
  int r = simple_arithmetic_syscall(a, b);
  printf(1, "a=%d b=%d -> %d (%s)\n", a, b, r, r == expected ? "ok" : "WRONG");
}

int
main(void)
{
  check(5, 3, 16);
  check(0, 4, -16);
  check(-2, 5, -21);
  exit();
}
