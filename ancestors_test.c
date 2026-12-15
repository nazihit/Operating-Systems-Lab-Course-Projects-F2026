#include "types.h"
#include "stat.h"
#include "user.h"

static void
three_generations(void)
{
  if(fork() == 0){
    if(fork() == 0){
      if(fork() == 0){
        get_ancestors(getpid());
        exit();
      }
      wait();
      exit();
    }
    wait();
    exit();
  }
  wait();
}

static void
zombie_case(void)
{
  int pid = fork();

  if(pid == 0)
    exit();
  sleep(10);
  get_ancestors(pid);
  wait();
}

static void
orphan_case(void)
{
  if(fork() == 0){
    if(fork() == 0){
      sleep(20);
      get_ancestors(getpid());
      exit();
    }
    exit();
  }
  wait();
  sleep(40);
}

int
main(void)
{
  printf(1, "--- three generations ---\n");
  three_generations();

  printf(1, "--- init and invalid pid ---\n");
  printf(1, "get_ancestors(1) = %d (expected 0)\n", get_ancestors(1));
  printf(1, "get_ancestors(9999) = %d (expected -1)\n", get_ancestors(9999));

  printf(1, "--- zombie ---\n");
  zombie_case();

  printf(1, "--- orphan ---\n");
  orphan_case();

  exit();
}
