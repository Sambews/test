#include <stdio.h>
#include <string.h>
#include <string>
#include <cstdlib>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>

using namespace std;

int openRead(char* fifo){
        int n;
        while((n = open(fifo, O_RDONLY | O_NONBLOCK)) == -1){
                if(errno == ENXIO){
                        usleep(100000);
                        continue;
                }
                else{
                        perror("Open read end");
                        exit(1);
                }
        }
        return n;
}

int openWrite(char* fifo){
        int n;
        while((n = open(fifo, O_WRONLY | O_NONBLOCK)) == -1){
                if(errno == ENXIO){
                        usleep(100000);
                        continue;
                }
                else{
                        perror("Open read end");
                        exit(1);
                }
        }
        return n;
}


void clearSTDIN(){
        while(getchar() != '\n' || getchar() != EOF);
}

int main(){
        char command[1028];
        bool running = true;

        char pipe0[] = "./tmp/pipe0";
        char pipe1[] = "./tmp/pipe1";
        char pipe2[] = "./tmp/pipe2";
        char pipe01[] = "./tmp/pipe01";
        char pipe12[] = "./tmp/pipe12";
        char pipe2p[] = "./tmp/pipe2p";

        mkfifo(pipe0, 0666);
        mkfifo(pipe1, 0666);
        mkfifo(pipe2, 0666);
        mkfifo(pipe01, 0666);
        mkfifo(pipe12, 0666);
        mkfifo(pipe2p, 0666);
        int fdin;
        int fdout;
        int fdcommand;
        int fdcommand1;
        int fdcommand2;
        int n;

        int pid0 = fork();
        if(pid0 == 0){
                //Process0

                fdcommand = openRead(pipe0);
                fdout = openWrite(pipe01);
                dup2(fdcommand, 0);
                dup2(fdout, 1);
                close(fdin);
                close(fdout);

                fprintf(stderr, "Process %s with pid %d started\n", "pipe0", getpid());
                while((n = read(0, command, sizeof(command))) > 0){
                        fprintf(stderr, "Process %s with pid %d recieved %s\n", "pipe0", getpid(), command);
                        system(command);
                        fprintf(stderr, "Process %s with pid %d completed %s\n", "pipe0", getpid(), command);

                        close(1);
                        fdout = openWrite(pipe01);
                        dup2(fdout, 1);
                        close(fdout);
                }
                fprintf(stderr, "Process %s with pid %d exiting\n", "pipe0", getpid());
                exit(0);
        }
        else{
                int pid1 = fork();
                if(pid1 == 0){
                        //Process1
                        fdcommand = openRead(pipe1);
                        fdin = openRead(pipe01);
                        fdout = openWrite(pipe12);
                        dup2(fdin, 0);
                        dup2(fdout, 1);
                        close(fdin);
                        close(fdout);

                        fprintf(stderr, "Process %s with pid %d started\n", "pipe1", getpid());
                        while((n = read(fdcommand, command, sizeof(command))) > 0){
                                fprintf(stderr, "Process %s with pid %d recieved %s\n", "pipe1", getpid(), command);
                                system(command);
                                fprintf(stderr, "Process %s with pid %d completed %s\n", "pipe1", getpid(), command);
                                close(1);
                                fdout = openWrite(pipe12);
                                dup2(fdout, 1);
                                close(fdout);
                        }

                        fprintf(stderr, "Process %s with pid %d exiting\n", "pipe1", getpid());
                        exit(0);
                }

                else{
                        int pid2 = fork();

                        if(pid2 == 0){
                                //Process 2
                                fdcommand = openRead(pipe2);
                                fdin = openRead(pipe12);
                                fdout = openWrite(pipe2p);
                                dup2(fdin, 0);
                                dup2(fdout, 1);
                                close(fdin);
                                close(fdout);

                                fprintf(stderr, "Process %s with pid %d started\n", "pipe2", getpid());

                                while((n = read(fdcommand, command, sizeof(command))) > 0){
                                        fprintf(stderr, "Process %s with pid %d recieved %s\n", "pipe2", getpid(), command);
                                        system(command);
                                        fprintf(stderr, "Process %s with pid %d completed %s\n", "pipe2", getpid(), command);
                                        close(1);
                                        fdout = openWrite(pipe2p);
                                        dup2(fdout, 1);
                                        close(fdout);
                                }

                                fprintf(stderr, "Process %s with pid %d exiting\n", "pipe2", getpid());
                                exit(0);
                        }

                        else{
                                //Parent
                                fdcommand = openWrite(pipe0);
                                fdcommand1 = openWrite(pipe1);
                                fdcommand2 = openWrite(pipe2);
                                fdin = openRead(pipe2p);

                                printf("shsh process %d has been created by %d\n", getpid(), getppid());
                                while(running){
                                        printf("shsh> ");
                                        if(scanf("%s", command) == -1){
                                                clearSTDIN();
                                                scanf("%s", command);
                                        }

                                        if(strcmp(command, "exit") == 0){
                                                running = false;
                                                return 0;
                                                close(fdin);
                                                close(fdcommand);
                                                close(fdcommand1);
                                                close(fdcommand2);
                                                kill(pid0, SIGKILL);
                                                kill(pid1, SIGKILL);
                                                kill(pid2, SIGKILL);
                                        }


                                        else if(strcmp(command, "cmd") == 0){
                                                fgets(command, sizeof(command), stdin);
                                                printf("shsh processing %s\n", command);
                                                system(command);
                                        }
                                        else if(strcmp(command, "TH") == 0){
                                                getchar();
                                                fgets(command, sizeof(command), stdin);
                                                int f = fork();
                                                if(f == 0){
                                                        char THcomm[] = "./TH.exe";
                                                        char* args[] = {THcomm, command, NULL};
                                                        printf("Child process: %d", getpid());
                                                        if(execvp(args[0], args) == -1){
                                                                perror("Issue with execlp");
                                                        }
                                                }
                                                else {
                                                        printf("shsh forked process %d to execute TH.exe\n", f);
                                                        wait(NULL);
                                                }
                                        }
                                        else if(strcmp(command, "pipe") == 0){
                                                fgets(command, sizeof(command), stdin);

                                                char cmd0[sizeof(command)];
                                                char cmd1[sizeof(command)];
                                                char cmd2[sizeof(command)];

                                                strcpy(cmd0, strtok(command, "|"));
                                                strcpy(cmd1, strtok(NULL, "|"));
                                                strcpy(cmd2, strtok(NULL, "|"));
                                                cmd2[strcspn(cmd2, "\n")] = '\0';

                                                write(fdcommand, cmd0, sizeof(command));
                                                write(fdcommand1, cmd1, sizeof(command));
                                                write(fdcommand2, cmd2, sizeof(command));
                                                printf("Process %s with pid %d finished sending %s, %s, %s\n", "shsh", getpid(), cmd0, cmd1, cmd2);
                                                char output[sizeof(command)];
                                                read(fdin, output, sizeof(output));
                                                printf("====Process %s with pid %d prints the output from %s====\n%s\n==========end output\n", "shsh", getpid(), cmd2, output);

                                        }
                                }
                        }
                }
        }

                printf("shsh process %d terminates\n", getpid());
        return 0;
}
