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

void sigint_handler(int sig)
{
    printf("\n[Client] Exiting...\n");
    exit(0);
}

int main()
{
    signal(SIGINT, sigint_handler);

    pid_t pid = getpid();
    long client_id = pid % 10000;

    printf("[Client] PID = %d | Client ID = %ld\n", pid, client_id);

    int words_qid  = msgget(WORDS_KEY, 0666);
    int vowels_qid = msgget(VOWELS_KEY, 0666);

    if (words_qid == -1 || vowels_qid == -1)
    {
        perror("[Client] Error accessing message queues ");
        exit(1);
    }

    char sentence[MAX_MSG_SIZE];
    char choice[16];

    while (1)
    {
        printf("\n[Client] Enter a sentence (or Ctrl+C to quit):\n> ");
        if (!fgets(sentence, sizeof(sentence), stdin)) break;

        sentence[strcspn(sentence, "\n")] = '\0';

        printf("[Client] Count WORDS or VOWELS? (enter W or V): ");
        if (!fgets(choice, sizeof(choice), stdin)) break;

        int use_words = (choice[0] == 'W' || choice[0] == 'w');

        struct msgbuff msg;
        msg.mtype = 1;
        msg.client_id = client_id;
        strncpy(msg.mtext, sentence, MAX_MSG_SIZE);

        int qid = use_words ? words_qid : vowels_qid;

        if(msgsnd(qid, &msg, sizeof(msg) - sizeof(long), 0) == -1)
        {
            perror("[Client] Error sending message or server might not be running anymore");
            continue;
        }

        struct msgbuff reply;
        if(msgrcv(qid, &reply, sizeof(reply) - sizeof(long), client_id, 0) == -1)
        {
            perror("[Client] Error receiving reply");
            continue;
        }

        printf("Result from server: %s\n", reply.mtext);
    }

    return 0;
}