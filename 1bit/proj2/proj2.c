#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/mman.h>

// Globální proměnné
int L;  // Počet lyžařů
int Z;  // Počet zastávek Z
int K;  // Kapacita skibusu
int TL; // Maximální čas čekání lyžařů
int TB; // Maximální doba jízdy autobusu mezi zastávkami
FILE* soubor;

// Struktura pro sdílenou paměť
typedef struct
{
    // Semafor pro přístup k autobusu
    sem_t bus_mutex;

    sem_t departure_mutex;

    // Ukazatel na semafory pro každou zastávku
    sem_t *stop_mutex;

    sem_t counter;

    int num_stops;

    // Další potřebné proměnné pro synchronizaci nebo sdílení dat
    // ...
} SharedMemory;

SharedMemory *shared_memory;

int skiers_at_stops[20]; //max stops



// Funkce pro inicializaci sdílené paměti
SharedMemory *create_shared_memory(int num_stops)
{
    // Vytvoření sdílené paměti pomocí mmap
    SharedMemory *shared_memory = mmap(NULL, sizeof(SharedMemory), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared_memory == MAP_FAILED)
    {
        perror("Failed to allocate shared memory");
        exit(1);
    }

    // Inicializace semaforu pro přístup k autobusu
    if (sem_init(&shared_memory->bus_mutex, 1, 1) == -1)
    {
        perror("Failed to initialize bus mutex semaphore");
        exit(1);
    }

    // Inicializace semaforu pro přístup k vystupu
    if (sem_init(&shared_memory->departure_mutex, 1, 1) == -1)
    {
        perror("Failed to initialize departure mutex semaphore");
        exit(1);
    }

    // Inicializace semaforu pro přístup counteru
    if (sem_init(&shared_memory->counter, 1, 1) == -1)
    {
        perror("Failed to initialize counter mutex semaphore");
        exit(1);
    }

    // Inicializace semaforů pro každou zastávku
    shared_memory->stop_mutex = mmap(NULL, num_stops * sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared_memory->stop_mutex == MAP_FAILED)
    {
        perror("Failed to allocate memory for stop mutex semaphores");
        exit(1);
    }
    for (int i = 0; i < num_stops; i++)
    {
        if (sem_init(&shared_memory->stop_mutex[i], 1, 1) == -1)
        {
            perror("Failed to initialize stop mutex semaphore");
            exit(1);
        }
    }

    // Uložení počtu zastávek
    shared_memory->num_stops = num_stops;

    return shared_memory;
}


// Funkce pro uvolnění sdílené paměti
void destroy_shared_memory(SharedMemory *shared_memory)
{
    // Odstranění semaforu pro přístup k autobusu
    sem_destroy(&shared_memory->bus_mutex);

    sem_destroy(&shared_memory->counter);

    sem_destroy(&shared_memory->departure_mutex);

    // Odstranění semaforů pro každou zastávku
    for (int i = 0; i < shared_memory->num_stops; i++)
    {
        sem_destroy(&shared_memory->stop_mutex[i]);
    }
    munmap(shared_memory->stop_mutex, shared_memory->num_stops * sizeof(sem_t));

    // Uvolnění paměti pomocí munmap
    munmap(shared_memory, sizeof(SharedMemory));
}



void skier_process(int skier_id)
{
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);
    fflush(NULL);
    srand(time(NULL)*getpid());
    skier_id++;

    fprintf(soubor,"L %d: started\n", skier_id);
    fflush(NULL);
    usleep(rand() % TL);
    
    int stop = (rand() % Z); // Náhodný výběr zastávky

    fprintf(soubor,"L %d: arrived to %d\n", skier_id, stop + 1); // Příjezd na zastávku
    fflush(NULL);
    sem_wait(&shared_memory->counter);
    skiers_at_stops[stop]++;
    //printf("SKIER at stop %d: %d\n",stop,skiers_at_stops[stop]);
    sem_post(&shared_memory->counter);

    sem_wait(&shared_memory->stop_mutex[stop]);
    fprintf(soubor,"L %d: boarding\n", skier_id);
    fflush(NULL);
    sem_post(&shared_memory->bus_mutex);

    sem_wait(&shared_memory->departure_mutex);
    fprintf(soubor,"L %d: going to ski\n", skier_id);
    fflush(NULL);
    sem_post(&shared_memory->bus_mutex);

    exit(0);
}

void bus_process()
{
    srand(time(NULL)*getpid());

    int ski_counter=0;
    int skiers_in = 0;
    int c=0;
    
    fprintf(soubor,"BUS started\n");
    fflush(NULL);
    while (1)
    {
        c++;
        for (int i = 0; i < Z; i++)
        {
            usleep(rand() % TL);
            fprintf(soubor,"BUS: arrived to stop %d\n", i + 1);
            fflush(NULL);
            //printf("BUS >skiers at stop %d: %d\n",i,skiers_at_stops[i]);
            for (; skiers_at_stops[i] > 0; skiers_at_stops[i]--)
            {
                sem_post(&shared_memory->stop_mutex[i]);
                sem_wait(&shared_memory->bus_mutex);
                skiers_in ++;
            }
            fprintf(soubor,"BUS: leaving stop %d\n", i + 1);
            fflush(NULL);
            
            
            
        }
        fprintf(soubor,"BUS: arived to final\n");
        fflush(NULL);

        for (; skiers_in > 0; skiers_in--)
        {
            sem_post(&shared_memory->departure_mutex);
            sem_wait(&shared_memory->bus_mutex);

            ski_counter++;
        }

        fprintf(soubor,"BUS: leaving final\n");
        fflush(NULL);
        
        if (ski_counter==L)
        {
            fprintf(soubor,"BUS: finish\n");
            fflush(NULL);
            break;
        }

        if (c==5)
        {

            break;
        }        
    }
    



    exit(0);
}

void process_generator()
{
    pid_t pid_b = fork();
    if (pid_b < 0)
    {
        exit(1);
    }
    if (pid_b == 0)
    {
        bus_process();
    }

    for (int i = 0; i < L; i++)
    {
        pid_t pid_l = fork();
        if (pid_l < 0)
        {
            exit(1);
        }
        if (pid_l == 0)
        {
            skier_process(i);
        }
    }
}

int main(int argc, char *argv[])
{


    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    // Kontrola počtu vstupních argumentů
    if (argc != 6)
    {
        fprintf(stderr, "Error: Invalid input\n");
        exit(1);
    }

    // Zpracování vstupních argumentů
    L = atoi(argv[1]);  // Počet lyžařů
    Z = atoi(argv[2]);  // Počet zastávek
    K = atoi(argv[3]);  // Kapacita skibusu
    TL = atoi(argv[4]); // Maximální čas čekání lyžařů
    TB = atoi(argv[5]); // Maximální doba jízdy autobusu mezi zastávkami
    //printf("L: %d\n", L);
    //printf("Z: %d\n", Z);

    soubor = fopen("proj2.out", "w");
    if (soubor == NULL) {
        printf("Soubor se nepodařilo otevřít.\n");
        exit(1); // Ukončení programu s chybou
    }


    // Kontrola platnosti vstupních argumentů
    if (L < 1 || L > 20000 || Z < 1 || Z > 10 || K < 10 || K > 100 || TL < 0 || TL > 10000 || TB < 0 || TB > 1000)
    {
        fprintf(stderr, "Error: Invalid input parameters\n");
        exit(1);
    }

    for (int count = 0; count < 20; count++)
    {
        skiers_at_stops[count]=0;

    }
    

    // Vytvoření sdílené paměti
    SharedMemory *shared_memory = create_shared_memory(Z);

    // Použití sdílené paměti
    // ...

    process_generator();

    // Uvolnění sdílené paměti
    destroy_shared_memory(shared_memory);
    fclose(soubor);

    exit(0);
}
