#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// find(path, target)
// 在以 path 为根的目录树中，查找所有名字恰好等于 target 的文件/目录，
// 找到后打印它们的完整路径。
void
find(char *path, char *target)
{
  char buf[512], *p;      // buf 用来拼接完整路径；p 指向 buf 末尾可写位置
  int fd;                 // 当前 path 打开的文件描述符
  struct dirent de;       // 读取目录项时使用
  struct stat st;         // 保存 stat/fstat 得到的文件信息

  // 先尝试打开 path。
  // 在 xv6 中，目录也可以像文件一样 open。
  if((fd = open(path, 0)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  // 用 fstat 查看 fd 对应文件的类型（普通文件 / 目录 / 设备等）
  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  // 如果 path 本身不是目录，而是普通文件/设备文件，
  // 那么它没有“子目录项”可读，不能像目录那样 while(read...) 遍历。
  // 这时只需要判断它“自己的名字”是否等于 target。
  //
  // 例如：find("a/b.txt", "b.txt")
  // 这时应该打印 a/b.txt。
  if(st.type == T_FILE || st.type == T_DEVICE){
    // 从 path 中取出最后一段文件名进行比较。
    // 例如：
    //   path = "a/b/c.txt"
    //   name 指向 "c.txt"
    char *name = path + strlen(path);
    while(name >= path && *name != '/')
      name--;
    name++;   // 跳过 '/'，指向最后一段名字开头

    if(strcmp(name, target) == 0){
      printf("%s\n", path);
    }

    close(fd);
    return;
  }

  // 走到这里说明 path 是目录。
  //
  // 下面要像 ls.c 那样构造一个路径前缀：
  //   buf = path + "/"
  //
  // 后续每次读到一个目录项 de.name，
  // 就把 de.name 拷贝到 p 指向的位置，从而得到：
  //   buf = path + "/" + de.name
  //
  // 例如：
  //   path = "a"
  //   buf 先变成 "a/"
  //   读到 de.name = "b.txt"
  //   buf 再变成 "a/b.txt"
  if(strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)){
    // +1 是给 '/'，另一个 +1 是给字符串结尾 '\0'
    fprintf(2, "find: path too long\n");
    close(fd);
    return;
  }

  strcpy(buf, path);
  p = buf + strlen(buf);  // p 指向 path 末尾 '\0' 的位置
  *p++ = '/';             // 在 path 后追加一个 '/'，然后 p 指向 '/' 后面

  // 逐个读取当前目录中的目录项。
  // read(fd, &de, sizeof(de)) 每次读取一个 struct dirent。
  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    // inum == 0 表示这个目录项是空槽，没有实际文件，直接跳过。
    if(de.inum == 0)
      continue;

    // de.name 是固定长度 DIRSIZ 的字符数组，
    // 不一定自带 '\0' 结尾，所以不要直接拿来当普通 C 字符串长期使用。
    //
    // 这里先把 de.name 拷贝到一个临时 name 数组里，并手动补 '\0'，
    // 这样后面 strcmp(name, "...") 才安全。
    char name[DIRSIZ + 1];
    memmove(name, de.name, DIRSIZ);
    name[DIRSIZ] = 0;

    // "." 表示当前目录，".." 表示父目录。
    // 如果递归进入这两个目录，会导致无限递归：
    //   find(a) -> find(a/.) -> find(a/./.) -> ...
    // 或
    //   find(a) -> find(a/..) -> find(parent) -> ...
    //
    // 所以必须跳过。
    if(strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
      continue;

    // 把当前目录项名字拼接到 buf 末尾。
    // 此时 buf 原本是 "path/"，拼接后变成 "path/name"。
    //
    // 注意这里拷贝的是 de.name（固定 DIRSIZ 字节），
    // 然后手动在末尾补 '\0'。
    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0;

    // 现在 buf 已经是完整路径，例如 "a/b.txt" 或 "a/c"。
    // 用 stat(buf, &st) 获取这个路径对应文件的详细信息。
    if(stat(buf, &st) < 0){
      fprintf(2, "find: cannot stat %s\n", buf);
      continue;
    }

    // 如果当前目录项名字恰好等于 target，就打印完整路径。
    //
    // 注意：
    //   比较时用 name（当前项的名字）
    //   打印时用 buf（完整路径）
    //
    // 例如：
    //   name = "b.txt"
    //   buf  = "a/b.txt"
    if(strcmp(name, target) == 0){
      printf("%s\n", buf);
    }

    // 如果当前目录项本身还是一个目录，就继续递归向下找。
    //
    // 这里传入的是完整路径 buf，例如：
    //   find("a/c", "d.txt")
    //
    // find 会在 a/c 这个子目录下继续遍历。
    if(st.type == T_DIR){
      find(buf, target);
    }
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  // 题目要求两个参数：
  //   find <path> <filename>
  //
  // 例如：
  //   find . b
  //
  // 表示：在当前目录 . 下查找所有名字为 b 的文件/目录。
  if(argc != 3){
    fprintf(2, "usage: find path filename\n");
    exit(1);
  }

  find(argv[1], argv[2]);
  exit(0);
}