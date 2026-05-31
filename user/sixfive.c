#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

char buf[512];

void
sixfive(int fd)
{
  int n, num = 0, innum = 0;
  while((n = read(fd, buf, sizeof(buf))) > 0) {
    for(int i = 0; i < n; i++) {
      char c = buf[i];
      if(c >= '0' && c <= '9') {
        num = num * 10 + (c - '0');
        innum = 1;
      } else if(innum) {
        if(num != 0 && (num % 5 == 0 || num % 6 == 0))
          printf("%d\n", num);
        num = 0;
        innum = 0;
      }
    }
  }
  if(innum && num != 0 && (num % 5 == 0 || num % 6 == 0))
    printf("%d\n", num);
}

int
main(int argc, char *argv[])
{
  if(argc < 2) {
    fprintf(2, "usage: sixfive file...\n");
    exit(1);
  }
  for(int i = 1; i < argc; i++) {
    int fd = open(argv[i], O_RDONLY);
    if(fd < 0) {
      fprintf(2, "sixfive: cannot open %s\n", argv[i]);
      exit(1);
    }
    sixfive(fd);
    close(fd);
  }
  exit(0);
}
