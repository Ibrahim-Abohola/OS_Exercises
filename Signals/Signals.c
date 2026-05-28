#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>


int childA = 0;
int childB = 0;
int timeout = 0;
char child_name;

void loser_handler(int sig)
{
    printf("I am child %c, and I received from my parent that I am the loser.\n", child_name);
    fflush(stdout);
    exit(0);
}

void timeout_child_handler(int sig)
{
    printf("I am the child and I could not find the file.\n");
    fflush(stdout);
    exit(0);
}

void alarm_handler(int sig)
{
    timeout = 1;
    kill(childA, SIGUSR2);
    kill(childB, SIGUSR2);
}

void sigchld_handler(int sig)
{
    int status;
    int pid = wait(&status);

     if (timeout)
    {
        wait(NULL);  
        exit(0);     
    }

    alarm(0);

    if (pid == childA)
    {
        printf("Parent: Child A found the file.\n");
        fflush(stdout);
        kill(childB, SIGUSR1);
    }
    else if (pid == childB)
    {
        printf("Parent: Child B found the file.\n");
        fflush(stdout);
        kill(childA, SIGUSR1);
    }

    wait(NULL);

    exit(0);
}

void search_files(char **files, int start, int end, long target)
{
    struct stat st;

    for (int i = start; i < end; i++)
    {
        if (stat(files[i], &st) == 0)
        {
            if (st.st_size == target)
            {
                printf("I found the file at location %d.\n", i);
                fflush(stdout);
                exit(0);
            }
        }
    }

    while (1)
        pause();
}

int main(int argc, char *argv[])
{
    if (argc < 3)
        return 1;

    long target = atol(argv[1]);
    int total = argc - 2;

    signal(SIGCHLD, sigchld_handler);
    signal(SIGALRM, alarm_handler);

    int mid;
    if (total % 2 == 0)
        mid = total / 2;
    else
        mid = total / 2 + 1;

    childA = fork();

    if (childA == 0)
    {
        child_name = 'A';
        signal(SIGUSR1, loser_handler);
        signal(SIGUSR2, timeout_child_handler);
        search_files(argv + 2, 0, mid, target);
    }

    childB = fork();

    if (childB == 0)
    {
        child_name = 'B';
        signal(SIGUSR1, loser_handler);
        signal(SIGUSR2, timeout_child_handler);
        search_files(argv + 2, mid, total, target);
    }

    alarm(5);

    while (1)
        pause();

    return 0;
}