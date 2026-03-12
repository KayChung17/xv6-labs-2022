#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main()
{
    int p1[2];
    int p2[2];
    pipe(p1);
    pipe(p2);
    char ping = '1';
    write(p1[1], &ping, 1);
    close(p1[1]);
    if(fork() == 0){
        char pong;
        if(read(p1[0], &pong, 1) == 1){
            int pid = getpid();
            printf("%d: received ping\n", pid);
            write(p2[1], &pong, 1);
        }
        close(p1[0]);
        close(p2[1]);
        exit(0);
    }
    close(p2[1]);
    char pong;
    if(read(p2[0], &pong, 1) == 1){
        int pid = getpid();
        printf("%d: received pong\n", pid);
    }
    close(p2[0]);
    exit(0);
}