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
 * Semaphore indices:
 *   sem[0]  SERVER_READY  – client waits on this before writing
 *   sem[1]  REQUEST_READY – client signals after writing request
 *   sem[2]  RESULT_READY  – client waits on this to read result
 */

#define SHM_KEY      9999
#define SEM_KEY      8888
#define SHM_SIZE     512
#define MSG_OFFSET   1
#define RES_OFFSET   257

#define SEM_SERVER_READY  0
#define SEM_REQUEST_READY 1
#define SEM_RESULT_READY  2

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

void sigint_handler(int sig)
{
    printf("\n[Client] Exiting client.\n");
    exit(0);
}

int main()
{
    signal(SIGINT, sigint_handler);

    printf("[Client] PID = %d\n", getpid());

    int shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) { perror("[Client] shmget"); exit(-1); }

    char *shm = (char *)shmat(shmid, NULL, 0);
    if (shm == (char *)-1) { perror("[Client] shmat"); exit(-1); }

    int semid = semget(SEM_KEY, 3, IPC_CREAT | 0666);
    if (semid == -1) { perror("[Client] semget"); exit(-1); }

    printf("[Client] Connected to shared memory and semaphores\n");

    char sentence[255];
    char choice[16];

    while (1)
    {
        printf("\n[Client] Enter a sentence (or Ctrl+C to quit):\n> ");
        if (fgets(sentence, sizeof(sentence), stdin) == NULL) break;
        sentence[strcspn(sentence, "\n")] = '\0';
        if (strlen(sentence) == 0) continue;

        printf("[Client] Count WORDS or VOWELS? (enter W or V): ");
        if (fgets(choice, sizeof(choice), stdin) == NULL) break;
        choice[strcspn(choice, "\n")] = '\0';

        char req_type;
        if (choice[0] == 'W' || choice[0] == 'w')       req_type = 'W';
        else if (choice[0] == 'V' || choice[0] == 'v')  req_type = 'V';
        else { printf("[Client] Invalid choice. Enter W or V.\n"); continue; }

        printf("[Client] Waiting for server to be ready...\n");
        sem_wait_op(semid, SEM_SERVER_READY); //down(SERVER_READY)

        shm[0] = req_type;
        strncpy(shm + MSG_OFFSET, sentence, 255);
        shm[MSG_OFFSET + 254] = '\0';

        sem_signal_op(semid, SEM_REQUEST_READY); //up(REQUEST_READY)

        sem_wait_op(semid, SEM_RESULT_READY); //down RESULT_READY

        printf("[Client] Result from server: %s\n", shm + RES_OFFSET);
    }

    shmdt(shm);
    return 0;
}
