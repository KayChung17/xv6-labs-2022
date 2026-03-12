#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

/* 假设文件结构是
a
├── b.txt
└── c
    └── d.txt
*/

char*
fmtname(char *path)
{
  static char buf[DIRSIZ+1]; // 静态缓冲区 buf,长度固定
  char *p;

  // Find first character after last slash.
  for(p=path+strlen(path); p >= path && *p != '/'; p--)  // 对指针加上一个整数 n，会得到指针向后移动 n 个元素后的地址
  // 找到路径中最后一个 '/' 之后的字符，即path的名字部分。指针 p 从路径末尾向前移动，直到遇到 / 或开头
    ;
  p++; // 指向文件名首字符

  // Return blank-padded name.
  if(strlen(p) >= DIRSIZ)
    return p;
  memmove(buf, p, strlen(p));
  memset(buf+strlen(p), ' ', DIRSIZ-strlen(p)); // 对齐输出
  return buf;
}

/*调用ls("a");*/ 

void
ls(char *path)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  /*得到目录 a 的文件描述符*/ 

  if((fd = open(path, 0)) < 0){ // 以只读方式打开，返回文件描述符
    fprintf(2, "ls: cannot open %s\n", path);
    return;
  }

  /*得到目录 a 的inode 信息，其中：st.type = T_DIR*/ 

  if(fstat(fd, &st) < 0){ // 获取文件状态信息
    fprintf(2, "ls: cannot stat %s\n", path);
    close(fd);
    return;
  }

  switch(st.type){ //switch case语句
  case T_DEVICE:
  case T_FILE:
    printf("%s %d %d %l\n", fmtname(path), st.type, st.ino, st.size);
    break;
    // 普通文件或设备直接打印格式化后的文件名、类型、inode 编号和大小

  /*a是一个目录*/
  case T_DIR: // 目录
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){ // 检查路径是否太长
      printf("ls: path too long\n");
      break;
    }
    strcpy(buf, path); // 构造buf 为当前目录路径
    p = buf+strlen(buf); // buf指向buf的第一个字节，让指针p = buf+buf的长度指向buf的末尾
    *p++ = '/'; // 在末尾添加斜杠（现在p指向斜杠后的位置）

    /*
    目录a在磁盘里的结构类似于| .      | ..     | b      | c      |
    .表示当前目录，..表示上一级目录
    现在循环逐个读取目录项
    注意：xv6 的 ls 不会递归进入目录
    */
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inum == 0) // 跳过空目录项。inum：这个文件/目录对应的 inode 编号
        continue;
      memmove(p, de.name, DIRSIZ); // p指向/后面的位置，现在把目录项里的名字拷贝到buf末尾
      p[DIRSIZ] = 0; // 补上字符串结束符 \0
      if(stat(buf, &st) < 0){ // 取这个文件的状态信息
        printf("ls: cannot stat %s\n", buf);
        continue;
      }
      printf("%s %d %d %d\n", fmtname(buf), st.type, st.ino, st.size);
    }
    break;
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  int i;

  if(argc < 2){
    ls(".");
    exit(0);
  }
  for(i=1; i<argc; i++)
    ls(argv[i]);
  exit(0);
}
