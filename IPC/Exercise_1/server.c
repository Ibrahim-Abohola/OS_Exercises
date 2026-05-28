#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>


#define MAX_MSG_SIZE 256
#define WORDS_KEY  1111
#define VOWELS_KEY 2222

struct msgbuff {
    long mtype;        // request type = 1
    long client_id;    //  client ID
    char mtext[MAX_MSG_SIZE];
};

int words_qid  = -1;
int vowels_qid = -1;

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
    printf("\n[Server] Removing message queues...\n");
    if (words_qid  != -1) msgctl(words_qid,  IPC_RMID, NULL);
    if (vowels_qid != -1) msgctl(vowels_qid, IPC_RMID, NULL);
    printf("[Server] Exiting.\n");
    exit(0);
}

int main()
{
    signal(SIGINT, sigint_handler);

    words_qid  = msgget(WORDS_KEY,  0666 | IPC_CREAT);
    vowels_qid = msgget(VOWELS_KEY, 0666 | IPC_CREAT);

    if (words_qid == -1 || vowels_qid == -1)
    {
        perror("msgget");
        exit(1);
    }
    printf("[Server] Message queues created successfully.\n");
    printf("[Server] Sleeping 10 seconds...\n");
    sleep(15);
    printf("[Server] Starting to process requests...\n");
    struct msgbuff msg;

    while (1)
    {
        /* WORDS queue */
        if (msgrcv(words_qid, &msg, sizeof(msg) - sizeof(long), 1, IPC_NOWAIT) != -1)
        {
            int result = count_words(msg.mtext);

            struct msgbuff reply;
            reply.mtype = msg.client_id;
            reply.client_id = msg.client_id;
            printf("[Server] WORDS request from client %ld: \"%s\"\n", msg.client_id, msg.mtext);
            printf("[Server] Words count = %d\n", result);
            snprintf(reply.mtext, sizeof(reply.mtext), "%d", result);

            if(msgsnd(words_qid, &reply, sizeof(reply) - sizeof(long), 0) == -1)
            {
                perror("[Server] Error sending reply on WORDS queue");
            }

            sleep(3);
        }

        /* VOWELS queue */
        if (msgrcv(vowels_qid, &msg, sizeof(msg) - sizeof(long), 1, IPC_NOWAIT) != -1)
        {
            int result = count_vowels(msg.mtext);

            struct msgbuff reply;
            reply.mtype = msg.client_id;
            reply.client_id = msg.client_id;
            printf("[Server] VOWELS request from client %ld: \"%s\"\n", msg.client_id, msg.mtext);
            printf("[Server] Vowels count = %d\n", result);
            snprintf(reply.mtext, sizeof(reply.mtext), "%d", result);

            if(msgsnd(vowels_qid, &reply, sizeof(reply) - sizeof(long), 0) == -1)
            {
                perror("[Server] Error sending reply on VOWELS queue");
            }

            sleep(3);
        }
    }

    return 0;
}