#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  char buf[512];          // 用来保存从标准输入读取的一整行
  int n;                  // read 的返回值
  int i;                  // 循环变量
  int pos = 0;            // 当前已经读入 buf 的位置
  char *argv_exec[MAXARG]; // MAXARG 在 kernel/param.h 中定义，是 xv6 允许的最大参数个数。

  if(argc < 2){
    fprintf(2, "usage: xargs command [args ...]\n");
    exit(1);
  }

  for(i = 1; i < argc; i++){  // 先把命令行中原本就有的参数复制到 argv_exec 中。 
    argv_exec[i - 1] = argv[i];
  }

  // 从标准输入中逐字符读取，直到遇到 '\n'，就把这一整行作为最后一个参数补到 argv_exec 后面，
  while((n = read(0, &buf[pos], 1)) > 0){
    if(buf[pos] == '\n'){
      buf[pos] = 0; // 把换行符替换为字符串结束符 '\0'，
      argv_exec[argc - 1] = buf;
      argv_exec[argc] = 0;   // exec 的参数数组必须以 0 结尾

      if(fork() == 0){
        exec(argv_exec[0], argv_exec);
        fprintf(2, "xargs: exec %s failed\n", argv_exec[0]);
        exit(1);
      } else {
        // 父进程等待子进程完成，再继续读下一行
        wait(0);
      }
     
      pos = 0; // 一行处理完成后，清空位置，准备读取下一行
    } else {
      pos++; // 如果读到的不是换行符，就继续向后存

      if(pos >= sizeof(buf) - 1){
        fprintf(2, "xargs: input line too long\n");
        exit(1);
      }
    }
  }
  // 如果输入最后一行“没有以 \n 结尾”，也应该执行一次。这种情况下 while 会结束，但 buf 里其实还存着，所以
  if(pos > 0){
    buf[pos] = 0;

    argv_exec[argc - 1] = buf;
    argv_exec[argc] = 0;

    if(fork() == 0){
      exec(argv_exec[0], argv_exec);
      fprintf(2, "xargs: exec %s failed\n", argv_exec[0]);
      exit(1);
    } else {
      wait(0);
    }
  }

  exit(0);
}