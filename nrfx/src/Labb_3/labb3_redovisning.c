#include "ltr303.h"

pthread_t producer;
pthread_t consumer;
pthread_t larm;

pthread_attr_t producer_attr;
pthread_attr_t consumer_attr;
pthread_attr_t larm_attr;

uint16_t ch0;
uint16_t ch1;

bool mätt_M;
bool mätt_L;

atomic_bool running = true;
int adapter_nr = 1;

pthread_mutex_t lock;


long min = 99999999;
long max = -99999999;

int pthread_create(pthread_t *restrict thread, const pthread_attr_t *restrict attr, void *(*start_routine)(void *), void *restrict arg);

int pthread_join(pthread_t thread, void **retval);

void *thread_function(void *arg) 
{
    int *id = arg;
    printf("Hello from Id: %d\n", *id);
    sleep(1+(rand()%10));
    printf("Goodbye from Id: %d\n", *id);

    return NULL;
} 

void *ping_thread_function(void *arg) 
{
    while (1) {
        printf("Ping thread...\n");
        sleep(1);
    }
    return NULL;
}

int pthread_cancel(pthread_t thread);

/* Lägg till ns nanosekunder till t */
void add_ns(struct timespec *t, long ns) {
    t->tv_nsec += ns;
    while (t->tv_nsec >= NS_PER_S) {
        t->tv_nsec -= NS_PER_S;
        t->tv_sec++;
    }
}

/* Returnerar a - b i nanosekunder */
long diff_ns(const struct timespec *a, const struct timespec *b) {
    return (a->tv_sec - b->tv_sec) * NS_PER_S + (a->tv_nsec - b->tv_nsec);
}


void program_exit(void)
{
    pthread_attr_destroy(&producer_attr);
    pthread_attr_destroy(&consumer_attr);
    pthread_attr_destroy(&larm_attr);

    pthread_mutex_destroy(&lock);
    
    pthread_join(producer, NULL);
    pthread_join(consumer, NULL);
    pthread_join(larm, NULL);

    printf("Min: %.1f us\n", min/1000.0);
    printf("Max %.1f us\n", max/1000.0);
    printf("Jitter: %.1f us\n", (max-min)/1000.0);
}

void *func_producer(void *arg)
{
    long latency_new;
    while(running)
    {
        pthread_mutex_lock(&lock);
        ch0 = sample_data_ch0();
        ch1 = sample_data_ch1();
        pthread_mutex_unlock(&lock);

        struct timespec next, now;
        clock_gettime(CLOCK_MONOTONIC, &next);
        add_ns(&next, producer_wait);
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        clock_gettime(CLOCK_MONOTONIC, &now);
        latency_new = diff_ns(&now, &next);
        
        if(latency_new < min)
            min = latency_new;
        if(latency_new > max)
            max = latency_new;
    }
}

void *func_larm(void *arg)
{
    while(running)
    {
        pthread_mutex_lock(&lock);
        if(ch0 < THRESHOLD && !mätt_M)
        {
            printf("Mörkt\n");
            mätt_M = true;
            mätt_L = false;
        }
        else if(ch0 > THRESHOLD && !mätt_L)
        {
            printf("Ljust\n");
            mätt_L = true;
            mätt_M = false;
        }
        pthread_mutex_unlock(&lock);

        struct timespec next, now;
        clock_gettime(CLOCK_MONOTONIC, &next);
        add_ns(&next, larm_wait);
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        clock_gettime(CLOCK_MONOTONIC, &now);
    }
}

void *func_consumer(void *arg)
{
    while(running)
    {
        pthread_mutex_lock(&lock);
        printf("CH0: %u    |    Gain: %u    |    1x Gain värde: %u\n", ch0, get_gain(), ch0/get_gain());
        printf("CH1: %u    |    Gain: %u    |    1x Gain värde: %u\n", ch1, get_gain(), ch1/get_gain());
        pthread_mutex_unlock(&lock);

        struct timespec next, now;
        clock_gettime(CLOCK_MONOTONIC, &next);
        add_ns(&next, consumer_wait);
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        clock_gettime(CLOCK_MONOTONIC, &now);
    }
}


int main(void)
{
    char user_choice;

    bool flag = true;

    pthread_mutex_init(&lock, NULL);

    struct sched_param producer_param = { .sched_priority = 82 };
    struct sched_param consumer_param = { .sched_priority = 80 };
    struct sched_param larm_param = { .sched_priority = 81 };

    if(init(adapter_nr) < 0)
    {
        printf("init kaboom :(\n");
        return -1;
    }

    if(set_active() < 0)
    {
        printf("set_active kaboom :(\n");
        return -1;
    }

    set_gain(1);
    printf("LTR303 active\n");

    printf("1. Ändra gain\n2. Avsluta\n\n");

    


    pthread_attr_init(&producer_attr);
    pthread_attr_setinheritsched(&producer_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&producer_attr, SCHED_FIFO);
    pthread_attr_setschedparam(&producer_attr, &producer_param);

    pthread_attr_init(&consumer_attr);
    pthread_attr_setinheritsched(&consumer_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&consumer_attr, SCHED_FIFO);
    pthread_attr_setschedparam(&consumer_attr, &consumer_param);

    pthread_attr_init(&larm_attr);
    pthread_attr_setinheritsched(&larm_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&larm_attr, SCHED_FIFO);
    pthread_attr_setschedparam(&larm_attr, &larm_param);

    int err = pthread_create(&producer, &producer_attr, func_producer, NULL);
    if (err != 0) 
    {
        printf("pthread_create: %s\n", strerror(err));
    }

    err = pthread_create(&consumer, &consumer_attr, func_consumer, NULL);
    if (err != 0) 
    {
        printf("pthread_create: %s\n", strerror(err));
    }

    err = pthread_create(&larm, &larm_attr, func_larm, NULL);
    if (err != 0) 
    {
        printf("pthread_create: %s\n", strerror(err));
    }

    scanf("%c", &user_choice);
    while(1)
    {
        switch(user_choice)
        {
            case '1':
                uint8_t new_gain;
                printf("Ange ny gain: ");
                scanf("%u", &new_gain);

                //Lås för att skydda i2c kommunikation
                mutex_lock(&lock);
                set_gain(new_gain);
                mutex_unlock(&lock);

                user_choice = '2';
                break;
            case '2':
                printf("Avslutar");
                running = false;
                program_exit();
                break;
            default:
                printf("skumt");
        }
    }
    return 0;
}