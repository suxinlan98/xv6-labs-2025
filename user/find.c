#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

// find all the files in a directory tree with a specific name.
// This exercise explores pathnames and directories, 
// and the system calls open, read, and fstat.

// ls实现的是当前文件夹，我们需要递归进入文件夹获得path+ls，path要更新
// 最简情况就是当前路径ls只有文件，此时就printf path/fmtname
// 当当前路径ls后既有文件夹也有文件，也就是fmtname(获得的只是一个文件名)，用while read
// 当当前路径是文件夹，获得ls作为path，递归，关注case T_DIR

char*
fmtname(char *path)
{
  static char buf[DIRSIZ+1];
  char *p;

  // Find first character after last slash.
  for(p=path+strlen(path); p >= path && *p != '/'; p--) // 找到最后一个/之后的文件开头字母
    ;
  p++;

  // Return blank-padded name.
  if(strlen(p) >= DIRSIZ)
    return p;
  memmove(buf, p, strlen(p)); // 把文件名放进buf里
  buf[strlen(p)] = '\0';
  return buf;
}

void find(char *path, char *name,char **exec_argv) {
    char buf[512], *p;
    int fd;
    struct dirent de;
    struct stat st;

    if((fd = open(path, O_RDONLY)) < 0){
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }

    if(fstat(fd, &st) < 0){
        fprintf(2, "find: cannot stat %s\n", path);
        close(fd);
        return;
    }

    // 核心修正 1: find 应该只处理目录。如果是文件，ls 的逻辑已经判断过了。
    // 如果 path 不是目录，说明我们递归到了一个文件，直接检查名字即可。
    if(st.type != T_DIR){
        // printf("./%s\n",name);
        if(strcmp(fmtname(path),name) == 0) printf("%s\n",path);
        close(fd);
        return;
    }

    // 检查路径长度，防止溢出
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
        printf("find: path too long\n");
        close(fd);
        return;
    }

    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';

    while(read(fd, &de, sizeof(de)) == sizeof(de)){
        if(de.inum == 0)
            continue;
        
        // 核心修正 2: 必须跳过 "." 和 ".."
        if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
            continue;

        // 拼接完整路径
        memmove(p, de.name, DIRSIZ);
        p[DIRSIZ] = '\0';

        // 获取当前这一项的状态
        if(stat(buf, &st) < 0){
            printf("find: cannot stat %s\n", buf);
            continue;
        }

        // 核心修正 3: 根据类型进行不同操作
        switch(st.type){
            case T_FILE:
            case T_DEVICE:
                // 如果是文件，比较文件名是否匹配

                //1.创建子进程fork2.跳过-exec3.使用exec(name,argv)4.wait
                //#define MAXARG       32  // max exec arguments
                if(strcmp(de.name, name) == 0){ // 这里执行exec
                    //printf("%s\n", buf);
                    if(exec_argv != 0){
                        if(fork() == 0){
                            char *cmd_args[MAXARG];
                            int j = 0;
                            while(exec_argv[j] != 0){
                                cmd_args[j] = exec_argv[j];
                                j++;
                            }
                            cmd_args[j] = buf;
                            cmd_args[j+1] = 0;
                            exec(cmd_args[0],cmd_args);
                            exit(1);
                        }
                        wait(0);
                    }
                    else printf("%s\n", buf);

                }
                break; // 确保文件处理完后跳出 switch，不再执行 T_DIR

            case T_DIR:
                // 如果是目录，递归进入
                find(buf, name,exec_argv);
                break;
        }
    }
    close(fd);
}

int main(int argc,char *argv[]){
    if(argc < 2){
        fprintf(2,"Usage: find <path> <name> or find <name>\n");
    }
    if(argc == 2){
        find(".",argv[1],0);
    }
    else{
        if(argc > 3 && strcmp(argv[3],"-exec") == 0){
            find(argv[1],argv[2],argv+4);
        }
        else 
        find(argv[1],argv[2],0);
    }

    exit(0);
}