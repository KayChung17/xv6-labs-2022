#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void next(int lrfd);
void wrap_next(int fd);

int main()
{
    int p1[2];
    pipe(p1);
    for(int i = 2; i < 35; i++){
        write(p1[1], &i, sizeof(i));

    }
    close(p1[1]);    
    next(p1[0]);
    exit(0);
}

void wrap_next(int fd){
    next(fd);
    exit(0);
}

void next(int lrfd){ //左边pipe的读端
    int d;
    if(read(lrfd, &d, sizeof(d)) != sizeof(d)){ //提取第一个素数作为这层的筛
        exit(0); //read返回0退出递归
    }
    printf("prime %d\n", d);

    int p2[2]; //创建下一个pipe
    pipe(p2);
    if(fork() == 0){
        close(p2[1]); //关闭子进程右管道的写端
        close(lrfd); //关闭子进程左管道
        wrap_next(p2[0]);
        close(p2[0]);
    }else{
        close(p2[0]);
        int n; //待筛选的数
        while(read(lrfd, &n, sizeof(n)) == sizeof(n)){ //read读取数据后就从管道移除
            if(n % d != 0){ //如果不能整除，留下
                write(p2[1], &n, sizeof(n)); //流到下一个管道
            }
        }
    }
    close(p2[1]);
    close(lrfd); //关闭用完的管道
    wait(0); //等待子进程结束
    exit(0);
}