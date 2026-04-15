#include "kernel/types.h"
#include "user/user.h"

void pingpong(int n_exchanges) {
    int p1[2], p2[2];
    char ball = 'x';
    
    if (pipe(p1) < 0 || pipe(p2) < 0) {
        printf("pipe failed\n");
        exit(1);
    }

    int start_ticks = uptime();

    int pid = fork();
    if (pid < 0) {
        printf("fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // 子进程 (响应者)
        close(p1[1]); // 关闭 p1 写端
        close(p2[0]); // 关闭 p2 读端

        for (int i = 0; i < n_exchanges; i++) {
            read(p1[0], &ball, 1);
            write(p2[1], &ball, 1);
        }
        exit(0);
    } else {
        // 父进程 (发起者)
        close(p1[0]); // 关闭 p1 读端
        close(p2[1]); // 关闭 p2 写端

        for (int i = 0; i < n_exchanges; i++) {
            write(p1[1], &ball, 1);
            read(p2[0], &ball, 1);
        }

        int end_ticks = uptime();
        wait(0);

        int total_ticks = end_ticks - start_ticks;
        // 假设 xv6 默认 1 秒约等于 10 ticks (具体取决于环境配置)
        // 交换次数 / (总滴答数 / 每秒滴答数)
        printf("Total ticks: %d\n", total_ticks);
        if (total_ticks > 0) {
            printf("Exchanges per tick: %d\n", n_exchanges / total_ticks);
        }
    }
}

int main(int argc, char *argv[]) {
    int n = 1000; // 默认交换 1000 次
    if (argc > 1) n = atoi(argv[1]);
    
    pingpong(n);
    exit(0);
}