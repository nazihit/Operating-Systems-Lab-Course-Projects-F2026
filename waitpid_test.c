#include "types.h"
#include "stat.h"
#include "user.h"

int
main(void)
{
  int pids[3];
  int delays[3] = {30, 10, 20};
  int i, r, pid;

  for(i = 0; i < 3; i++){
    pid = fork();

    if(pid < 0){
      printf(1, "fork failed\n");
      exit();
    }

    if(pid == 0){
      sleep(delays[i]);
      printf(1, "child %d (pid %d) exiting\n", i, getpid());
      exit();
    }

    pids[i] = pid;
  }

  for(i = 0; i < 3; i++){
    r = waitpid(pids[i]);
    printf(1, "waitpid(%d) returned %d (%s)\n",
           pids[i], r, r == pids[i] ? "ok" : "WRONG");
  }

  pid = fork();

  if(pid < 0){
    printf(1, "fork failed\n");
    exit();
  }

  if(pid == 0){
    sleep(5);
    exit();
  }

  r = waitpid(-1);
  printf(1, "waitpid(-1) returned %d (%s)\n",
         r, r == pid ? "ok" : "WRONG");

  printf(1, "waitpid(self): %d (expected -1)\n", waitpid(getpid()));
  printf(1, "waitpid(already reaped): %d (expected -1)\n", waitpid(pids[0]));
  printf(1, "waitpid(9999): %d (expected -1)\n", waitpid(9999));
  printf(1, "waitpid(0): %d (expected -1)\n", waitpid(0));
  printf(1, "waitpid(-5): %d (expected -1)\n", waitpid(-5));

  pid = fork();

  if(pid < 0){
    printf(1, "fork failed\n");
    exit();
  }

  if(pid == 0){
    sleep(5);
    exit();
  }

  r = wait();
  printf(1, "wait() returned %d (%s)\n",
         r, r == pid ? "ok" : "WRONG");

  exit();
}
