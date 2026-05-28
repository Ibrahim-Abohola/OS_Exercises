#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>


int main(int argc, char *argv[])
{
    if (argc != 4)
        return 1;

    char *filePath = argv[1];
    int N = atoi(argv[2]);
    int V = atoi(argv[3]);

    FILE *file = fopen(filePath, "r");
    if (file == NULL)
        return 1;

    int M;
    fscanf(file, "%d", &M);

    int items[M];
    int price[M];

    for (int i = 0; i < M; i++)
        fscanf(file, "%d %d", &items[i], &price[i]);

    fclose(file);

    int baseOrders = M / N;
    int remainder = M % N;

    int pids[N];
    int results[N];

    for (int i = 0; i < N; i++)
    {
        int pid = fork();

        if (pid == 0)
        {
            int start = i * baseOrders;
            int end = start + baseOrders;

            if (i == N - 1)
                end += remainder;

            int count = 0;

            for (int j = start; j < end; j++)
            {
                int total = items[j] * price[j];
                if (total >= V)
                    count++;
            }

            exit(count);
        }
        else
        {
            pids[i] = pid;
        }
    }

    for (int i = 0; i < N; i++)
    {
        int status;
        int finishedpid = wait(&status);

        for (int j = 0; j < N; j++)
        {
            if (pids[j] == finishedpid)
            {
                results[j] = WEXITSTATUS(status);
                break;
            }
        }
    }

    for (int i = 0; i < N; i++)
    {
        printf("%d", results[i]);
        if (i != N - 1)
            printf(" ");
    }

    return 0;
}