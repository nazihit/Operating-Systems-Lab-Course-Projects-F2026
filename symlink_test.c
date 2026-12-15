#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

static void
report(char *name, int ok)
{
  printf(1, "%s: %s\n", name, ok ? "ok" : "FAIL");
}

static void
writefile(char *path, char *s)
{
  int fd = open(path, O_CREATE | O_RDWR);

  if(fd < 0)
    return;
  write(fd, s, strlen(s));
  close(fd);
}

static int
readfile(char *path, int flags, char *buf, int size)
{
  int fd, n;

  fd = open(path, flags);
  if(fd < 0)
    return -1;
  n = read(fd, buf, size - 1);
  close(fd);
  if(n < 0)
    return -1;
  buf[n] = 0;
  return n;
}

int
main(void)
{
  char buf[64];
  int fd, ok;

  unlink("/file");
  unlink("/l1");
  unlink("/a");
  unlink("/b");
  unlink("/c");
  unlink("/dang");
  unlink("/la");
  unlink("/lb");

  writefile("/file", "hello");
  symlink("/file", "/l1");

  ok = readfile("/l1", O_RDONLY, buf, sizeof(buf)) > 0 && strcmp(buf, "hello") == 0;
  fd = open("/l1", O_RDWR);
  if(fd >= 0){
    write(fd, "HELLO", 5);
    close(fd);
  }
  ok = ok && readfile("/file", O_RDONLY, buf, sizeof(buf)) > 0 && strcmp(buf, "HELLO") == 0;
  report("write via link, read via file", ok);

  writefile("/c", "chain");
  symlink("/c", "/b");
  symlink("/b", "/a");
  ok = readfile("/a", O_RDONLY, buf, sizeof(buf)) > 0 && strcmp(buf, "chain") == 0;
  report("chain a -> b -> c", ok);

  symlink("/nowhere", "/dang");
  printf(1, "dangling link open: %d (expected -1)\n", open("/dang", O_RDONLY));

  symlink("/lb", "/la");
  symlink("/la", "/lb");
  printf(1, "loop a -> b -> a open: %d (expected -1)\n", open("/la", O_RDONLY));

  ok = readfile("/l1", O_RDONLY | O_NOFOLLOW, buf, sizeof(buf)) > 0;
  printf(1, "O_NOFOLLOW read target: %s\n", ok ? buf : "FAIL");

  unlink("/l1");
  fd = open("/file", O_RDONLY);
  printf(1, "unlink link: target %s\n", fd >= 0 ? "still exists" : "GONE (FAIL)");
  if(fd >= 0)
    close(fd);

  printf(1, "O_CREATE|O_NOFOLLOW open: %d (expected -1)\n",
         open("/new1", O_CREATE | O_NOFOLLOW));
  printf(1, "new1 was created: %s\n", open("/new1", O_RDONLY) >= 0 ? "yes (FAIL)" : "no (ok)");

  printf(1, "O_CREATE on existing link: %d (expected -1)\n", open("/a", O_CREATE | O_RDWR));
  printf(1, "O_CREATE on dangling link: %d (expected -1)\n", open("/dang", O_CREATE | O_RDWR));

  printf(1, "symlink on existing path: %d (expected -1)\n", symlink("/file", "/file"));

  exit();
}
