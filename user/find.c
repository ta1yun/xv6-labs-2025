#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"

static void
find(char *dir, char *name, char **cmd)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if((fd = open(dir, O_RDONLY)) < 0){
    fprintf(2, "find: cannot open %s\n", dir);
    return;
  }

  strcpy(buf, dir);
  p = buf + strlen(buf);
  *p++ = '/';

  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;
    if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
      continue;

    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0;

    if(stat(buf, &st) < 0)
      continue;

    if(st.type == T_DIR){
      find(buf, name, cmd);
    } else if(strcmp(de.name, name) == 0){
      if(cmd){
        int nargs = 0;
        while(cmd[nargs]) nargs++;
        char **argv = malloc((nargs + 2) * sizeof(char*));
        for(int i = 0; i < nargs; i++)
          argv[i] = cmd[i];
        argv[nargs] = buf;
        argv[nargs+1] = 0;
        int pid = fork();
        if(pid == 0){
          exec(argv[0], argv);
          exit(1);
        }
        wait(0);
        free(argv);
      } else {
        printf("%s\n", buf);
      }
    }
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  if(argc < 3){
    fprintf(2, "usage: find dir name [-exec cmd...]\n");
    exit(1);
  }

  char **cmd = 0;
  for(int i = 3; i < argc; i++){
    if(strcmp(argv[i], "-exec") == 0 && i + 1 < argc){
      cmd = argv + i + 1;
      break;
    }
  }

  find(argv[1], argv[2], cmd);
  exit(0);
}
