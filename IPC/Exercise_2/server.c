#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>


/*
 * Shared memory layout:
 *   [0]         : request type  ('W' = words, 'V' = vowels)
 *   [1..256]    : the sentence  
 *   [257..272]  : the result    
 *
 * Semaphores (3 semaphores):
 *   sem[0]  SERVER_READY  – server signals it is idle and waiting
 *   sem[1]  REQUEST_READY – client signals a request has been written
 *   sem[2]  RESULT_READY  – server signals the result has been written
 */

#define SHM_KEY      9999
#define SEM_KEY      8888
#define SHM_SIZE     512
#define MSG_OFFSET   1       /* sentence starts at byte 1 */
#define RES_OFFSET   257     /* result  starts at byte 257 */

/* semaphore indices */
#define SEM_SERVER_READY  0
#define SEM_REQUEST_READY 1
#define SEM_RESULT_READY  2

int shmid = -1;
int semid = -1;

union semun {
    int              val;
    struct semid_ds *buf;
    unsigned short  *array;
};

void sem_wait_op(int semid, int sem_num)
{
    struct sembuf op = { sem_num, -1, 0 };
    if (semop(semid, &op, 1) == -1) { perror("semop wait"); exit(-1); }
}

void sem_signal_op(int semid, int sem_num)
{
    struct sembuf op = { sem_num, 1, 0 };
    if (semop(semid, &op, 1) == -1) { perror("semop signal"); exit(-1); }
}

/* ---- counting helpers ---- */
int count_vowels(const char *str)
{
    int count = 0;
    while (*str)
    {
        char c = *str;
        if (c=='a'||c=='e'||c=='i'||c=='o'||c=='u'||
            c=='A'||c=='E'||c=='I'||c=='O'||c=='U')
            count++;
        str++;
    }
    return count;
}

int count_words(const char *str)
{
    int count = 0, in_word = 0;
    while (*str)
    {
        if (*str != ' ' && in_word == 0) { count++; in_word = 1; }
        else if (*str == ' ')            { in_word = 0; }
        str++;
    }
    return count;
}

void sigint_handler(int sig)
{
    printf("\n[Server] Cleaning up  ...\n");
    if (shmid != -1) shmctl(shmid, IPC_RMID, NULL);
    if (semid != -1) semctl(semid, 0, IPC_RMID);
    printf("[Server] Exiting.\n");
    exit(0);
}

int main()
{
    signal(SIGINT, sigint_handler);

    shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) { perror("[Server] shmget"); exit(-1); }

    char *shm = (char *)shmat(shmid, NULL, 0);
    if (shm == (char *)-1) { perror("[Server] shmat"); exit(-1); }

    printf("[Server] Shared memory created.\n");

    semid = semget(SEM_KEY, 3, IPC_CREAT | 0666);
    if (semid == -1) { perror("[Server] semget"); exit(-1); }

    union semun su;
    su.val = 1; semctl(semid, SEM_SERVER_READY,  SETVAL, su);
    su.val = 0; semctl(semid, SEM_REQUEST_READY, SETVAL, su);
    su.val = 0; semctl(semid, SEM_RESULT_READY,  SETVAL, su);

    printf("[Server] Semaphores created. \n");
    printf("[Server] Sleeping 10 seconds before processing...\n");
    sleep(15);
    printf("[Server] Starting to process requests...\n");

    while (1)
    {
        printf("[Server] Waiting for a request...\n");
        sem_wait_op(semid, SEM_REQUEST_READY); //down(REQUEST_READY)

        char req_type = shm[0];
        char *sentence = shm + MSG_OFFSET;

        printf("[Server] Request type: %c  |  Sentence: \"%s\"\n",
               req_type, sentence);

        int result = 0;
        if (req_type == 'W' || req_type == 'w'){
            result = count_words(sentence);
            printf("[Server] Words count = %d\n", result);
        }
        else if (req_type == 'V' || req_type == 'v'){
            result = count_vowels(sentence);
            printf("[Server] Vowels count = %d\n", result);
        }
        else
            printf("[Server] Unknown request type '%c'\n", req_type);


        snprintf(shm + RES_OFFSET, SHM_SIZE - RES_OFFSET, "%d", result);

        sem_signal_op(semid, SEM_RESULT_READY); //up(RESULT_READY)

        sleep(3); 

        sem_signal_op(semid, SEM_SERVER_READY); //up(SERVER_READY)
    }

    shmdt(shm);
    return 0;
}
