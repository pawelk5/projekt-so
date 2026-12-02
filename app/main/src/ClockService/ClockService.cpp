#include "ClockService.hpp"
#include "Config/Config.hpp"
#include <cstddef>
#include <iostream>
#include <unistd.h>
#include <semaphore.h>

extern sem_t g_clockInitSem;
int g_clockStatus;

void* ClockThread(void* arg) {
    if (arg == NULL) {
        g_clockStatus = -1;
        sem_post(&g_clockInitSem);
        std::cout << "Couldn't start clock thread!" << std::endl;
        return nullptr;
    }
    g_clockStatus = 1;
    sem_post(&g_clockInitSem);

    int* simulationTime = (int*)(arg);
    (*simulationTime) = 0;
    while (1) {
        usleep(r_MICROSECOND_COUNTER_SLEEP_TIME);
        (*simulationTime)++;
    }

    return nullptr;
}