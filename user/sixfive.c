// 打开文件->读->检查1. -\r\t\n./, 
//2.5 3.6->是则输出，不是则继续读
//两派:一派是符号或非56，一派是56

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int check56(int num){
    if(num % 5 == 0 || num % 6 == 0){
        return 1;
    }
    return 0;
}

//06
int main(int argc,char *argv[]){
    if(argc < 2){
        exit(0);
    }

    char *delims = " -\r\t\n./,";
    char buf[1];

    for(int i = 1;i < argc;i++){
        int val = 0;
        int fd = open(argv[i],O_RDONLY);
        if(fd < 0) continue;

        while(read(fd,buf,1)){ // offset会自动接着读
            if(strchr(delims,*buf) != 0){
                if(check56(val)){
                    printf("%d\n",val); 
                }
                val = 0;
                continue;
            }
            else if(*buf >= '0' && *buf <= '9'){
                val = val * 10 + (*buf - '0');
            }
        }
        if(check56(val)){
            printf("%d\n",val);  
        }
        
        close(fd);
    }

    exit(0);
}

