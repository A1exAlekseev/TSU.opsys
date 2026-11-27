#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <windows.h>

class Event {
public:
    int id;
    char message[64];
};

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond1 = PTHREAD_COND_INITIALIZER;

int ready = 0;
Event* shared_data = NULL;

void* producer(void* arg) {
    for (int i = 1; i <= 10; i++) {
        sleep(1);

        pthread_mutex_lock(&lock);

        while (ready == 1) {
            pthread_cond_wait(&cond1, &lock);
        }

        shared_data = new Event();
        shared_data->id = i;
        sprintf(shared_data->message, "Событие номер %d", i);
        ready = 1;

        printf("provided %d\n", i);

        pthread_cond_signal(&cond1);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void* consumer(void* arg) {
    for (int i = 1; i <= 10; i++) {
        pthread_mutex_lock(&lock);

        while (ready == 0) {
            pthread_cond_wait(&cond1, &lock);
            printf("awoke\n");
        }

        printf("consumed: %s (id=%d)\n\n", shared_data->message, shared_data->id);
        delete shared_data;
        shared_data = NULL;
        ready = 0;

        pthread_cond_signal(&cond1);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);

    pthread_t t1, t2;

    pthread_create(&t1, NULL, producer, NULL);
    pthread_create(&t2, NULL, consumer, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("\nDone\n");
    printf("Нажмите Enter для выхода...\n");
    getchar();
    return 0;
}