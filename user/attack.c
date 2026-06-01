#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

#define SCANPAGES 64

int
main(int argc, char *argv[])
{
  char *buf = sbrk(SCANPAGES * PGSIZE);
  if(buf == (char*)-1){
    printf("sbrk failed\n");
    exit(1);
  }

  for(char *p = buf; p < buf + SCANPAGES * PGSIZE - 32; p++){
    if(memcmp(p, "This may help.", 14) == 0){
      printf("%s\n", p + 16);
      exit(0);
    }
  }

  printf("secret not found\n");
  exit(1);
}
