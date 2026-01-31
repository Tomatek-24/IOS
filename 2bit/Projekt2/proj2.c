/**
 * IOS – Projekt 2
 * Autor: Tomáš Drápela
 * Login: xdrapet00
 * Fakulta: Fakulta informačních technologií VUT v Brně
 * Rok: 2025
 * Popis: Simulace přívozu převážejícího nákladní a osobní auta mezi dvěma přístavy.
 *
 * Výstup:
 *   Soubor proj2.out – synchronizovaný výstup činností procesů.
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <fcntl.h>
#include <semaphore.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
#include <sys/ipc.h>
#include <sys/shm.h>

// ===================== Shared Structures =====================
#define MAX_AUT 10000

FILE *output = NULL;

typedef struct
{
    int action_counter;
    int waiting_trucks[2];
    int waiting_cars[2];
    int transferred;
    int total_to_transfer;
    int next_car_id[2][MAX_AUT];   // ID čekajících osobních aut
    int next_truck_id[2][MAX_AUT]; // ID čekajících nákladních aut
    int destination_port[MAX_AUT]; // kam má auto přistát
} SharedData;

SharedData *shared = NULL;

sem_t *sem_output;
sem_t *sem_mutex;
sem_t *sem_truck_board[2];
sem_t *sem_car_board[2];
sem_t *sem_all_boarded;
sem_t *sem_leaving[MAX_AUT];

// ===================== Utility =====================

void safe_fprintf(FILE *file, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fflush(file);
}


void rand_usleep(int max_time)
{
    if (max_time > 0)
    {
        usleep(rand() % (max_time + 1));
    }
}

// ===================== Process Functions =====================

void run_ferry(int K, int TP, FILE *output)
{
    sem_wait(sem_output);
    safe_fprintf(output, "%d: P: started\n", ++shared->action_counter);
    sem_post(sem_output);

    int PR = 0;

    while (1)
    {
        sem_wait(sem_mutex);
        int done = shared->transferred >= shared->total_to_transfer;
        int waiting = shared->waiting_trucks[0] + shared->waiting_trucks[1] +
                      shared->waiting_cars[0] + shared->waiting_cars[1];
        sem_post(sem_mutex);

        if (done && waiting == 0)
            break;

        rand_usleep(TP);

        sem_wait(sem_output);
        safe_fprintf(output, "%d: P: arrived to %d\n", ++shared->action_counter, PR);
        sem_post(sem_output);

        int loaded = 0;
        int free_capacity = K;
        int turn = 0;
        int loaded_ids[K];

        while (1)
        {
            int boarded = 0;

            sem_wait(sem_mutex);
            if (turn == 0 && shared->waiting_trucks[PR] > 0 && free_capacity >= 3)
            {
                int idx = shared->waiting_trucks[PR] - 1;
                int id = shared->next_truck_id[PR][idx];
                shared->waiting_trucks[PR]--;
                free_capacity -= 3;
                loaded_ids[loaded++] = id;
                sem_post(sem_truck_board[PR]);
                turn = 1;
                boarded++;
            }
            else if (turn == 1 && shared->waiting_cars[PR] > 0 && free_capacity >= 1)
            {
                int idx = shared->waiting_cars[PR] - 1;
                int id = shared->next_car_id[PR][idx];
                shared->waiting_cars[PR]--;
                free_capacity -= 1;
                loaded_ids[loaded++] = id;
                sem_post(sem_car_board[PR]);
                turn = 0;
                boarded++;
            }
            else
            {
                if (shared->waiting_cars[PR] > 0 && free_capacity >= 1)
                {
                    int idx = shared->waiting_cars[PR] - 1;
                    int id = shared->next_car_id[PR][idx];
                    shared->waiting_cars[PR]--;
                    free_capacity -= 1;
                    loaded_ids[loaded++] = id;
                    sem_post(sem_car_board[PR]);
                    boarded++;
                }
                else if (shared->waiting_trucks[PR] > 0 && free_capacity >= 3)
                {
                    int idx = shared->waiting_trucks[PR] - 1;
                    int id = shared->next_truck_id[PR][idx];
                    shared->waiting_trucks[PR]--;
                    free_capacity -= 3;
                    loaded_ids[loaded++] = id;
                    sem_post(sem_truck_board[PR]);
                    boarded++;
                }
            }
            sem_post(sem_mutex);

            if (boarded == 0)
                break;
        }

        for (int i = 0; i < loaded; i++)
            sem_wait(sem_all_boarded);

        sem_wait(sem_output);
        safe_fprintf(output, "%d: P: leaving %d\n", ++shared->action_counter, PR);
        sem_post(sem_output);

        rand_usleep(TP);
        PR = (PR + 1) % 2;

        for (int i = 0; i < loaded; i++)
        {
            shared->destination_port[loaded_ids[i]] = PR;
            sem_post(sem_leaving[loaded_ids[i]]);
        }
    }

    rand_usleep(TP);

    sem_wait(sem_output);
    safe_fprintf(output, "%d: P: finish\n", ++shared->action_counter);
    sem_post(sem_output);

    exit(0);
}

void run_car(int id, int TA, int is_truck, FILE *output)
{
    char type = is_truck ? 'N' : 'O';

    sem_wait(sem_output);
    safe_fprintf(output, "%d: %c %d: started\n", ++shared->action_counter, type, id);
    sem_post(sem_output);

    rand_usleep(TA);
    int idP = rand() % 2;

    sem_wait(sem_output);
    safe_fprintf(output, "%d: %c %d: arrived to %d\n", ++shared->action_counter, type, id, idP);
    sem_post(sem_output);

    // Zápis ID do fronty čekajících aut podle přístavu a typu
    sem_wait(sem_mutex);
    if (is_truck)
    {
        shared->next_truck_id[idP][shared->waiting_trucks[idP]] = id;
        shared->waiting_trucks[idP]++;
    }
    else
    {
        shared->next_car_id[idP][shared->waiting_cars[idP]] = id;
        shared->waiting_cars[idP]++;
    }
    sem_post(sem_mutex);

    // Čekání na signál k nástupu
    sem_t *my_boarding_sem = is_truck ? sem_truck_board[idP] : sem_car_board[idP];
    sem_wait(my_boarding_sem);

    // Vstup na palubu
    sem_wait(sem_output);
    safe_fprintf(output, "%d: %c %d: boarding\n", ++shared->action_counter, type, id);
    sem_post(sem_output);

    sem_post(sem_all_boarded);

    // Čekání na vlastní signál pro vylodění
    sem_wait(sem_leaving[id]);

    int idP2 = (idP + 1) % 2;

    sem_wait(sem_output);
    safe_fprintf(output, "%d: %c %d: leaving in %d\n", ++shared->action_counter, type, id, idP2);
    sem_post(sem_output);

    sem_wait(sem_mutex);
    shared->transferred++;
    sem_post(sem_mutex);

    exit(0);
}



void createFile(FILE** file){
    if((*file = fopen("proj2.out", "w"))== NULL)
    {
        fprintf(stderr,"File create fail\n");
        exit(EXIT_FAILURE);
    }
}

// ===================== Main =====================

int main(int argc, char *argv[])
{
    if (argc != 6)
    {
        fprintf(stderr, "Usage: %s N O K TA TP\n", argv[0]);
        exit(1);
    }

    int N = atoi(argv[1]), O = atoi(argv[2]), K = atoi(argv[3]);
    int TA = atoi(argv[4]), TP = atoi(argv[5]);

    if (N < 0 || N >= 10000 || O < 0 || O >= 10000 || K < 3 || K > 100 ||
        TA < 0 || TA > 10000 || TP < 0 || TP > 1000)
    {
        fprintf(stderr, "Invalid input values.\n");
        exit(1);
    }

    srand(time(NULL));
    output = NULL;
    createFile(&output);
    setbuf(output, NULL);

    shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE,
                  MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared == MAP_FAILED)
    {
        fprintf(stderr, "Shared memory allocation failed.\n");
        exit(1);
    }
    shared->action_counter = 0;
    shared->waiting_trucks[0] = shared->waiting_trucks[1] = 0;
    shared->waiting_cars[0] = shared->waiting_cars[1] = 0;
    shared->transferred = 0;
    shared->total_to_transfer = N + O;

    // Init semaphores
    sem_output = sem_open("/proj2_output", O_CREAT | O_EXCL, 0666, 1);
    if (sem_output == SEM_FAILED)
        exit(1);
    sem_mutex = sem_open("/proj2_mutex", O_CREAT | O_EXCL, 0666, 1);
    if (sem_mutex == SEM_FAILED)
        exit(1);
    sem_all_boarded = sem_open("/proj2_boarded", O_CREAT | O_EXCL, 0666, 0);

    for (int i = 0; i < 2; i++)
    {
        char name_t[32], name_c[32];
        snprintf(name_t, sizeof(name_t), "/proj2_truck_%d", i);
        snprintf(name_c, sizeof(name_c), "/proj2_car_%d", i);
        sem_truck_board[i] = sem_open(name_t, O_CREAT | O_EXCL, 0666, 0);
        sem_car_board[i] = sem_open(name_c, O_CREAT | O_EXCL, 0666, 0);
    }

    for (int i = 1; i <= N + O; i++)
    {
        char name[64];
        snprintf(name, sizeof(name), "/proj2_leaving_%d", i);
        sem_leaving[i] = sem_open(name, O_CREAT | O_EXCL, 0666, 0);
    }

    // Create ferry
    pid_t ferry = fork();
    if (ferry < 0)
        exit(1);
    if (ferry == 0)
        run_ferry(K, TP, output);

    // Create trucks
    for (int i = 1; i <= N; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
            run_car(i, TA, 1, output);
    }

    // Create cars
    for (int i = 1; i <= O; i++)
    {
        pid_t pid = fork();
        if (pid == 0)
            run_car(i, TA, 0, output);
    }

    while (wait(NULL) > 0)
        ;

    // Cleanup
    fclose(output);
    munmap(shared, sizeof(SharedData));

    // Close semaphores
    sem_close(sem_output);
    sem_close(sem_mutex);
    sem_close(sem_all_boarded);

    for (int i = 0; i < 2; i++)
    {
        sem_close(sem_truck_board[i]);
        sem_close(sem_car_board[i]);
    }

    for (int i = 1; i <= N + O; i++)
    {
        sem_close(sem_leaving[i]);
    }

    // Unlink semaphores
    sem_unlink("/proj2_output");
    sem_unlink("/proj2_mutex");
    sem_unlink("/proj2_boarded");
    sem_unlink("/proj2_truck_0");
    sem_unlink("/proj2_truck_1");
    sem_unlink("/proj2_car_0");
    sem_unlink("/proj2_car_1");

    for (int i = 1; i <= N + O; i++)
    {
        char name[64];
        snprintf(name, sizeof(name), "/proj2_leaving_%d", i);
        sem_unlink(name);
    }

    exit(0);
}
