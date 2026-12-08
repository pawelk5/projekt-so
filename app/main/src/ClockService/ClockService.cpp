#include "ClockService.hpp"
#include "Config/Config.hpp"
#include <cstddef>
#include <iostream>
#include <unistd.h>
#include <semaphore.h>
#include <signal.h>
#include "SimulationData.hpp"

extern sem_t g_clockInitSem;
int g_clockStatus;

enum CLOCK_STATE : int {
    BEFORE_OPENED,
    OPENED,
    AFTER_CLOSING
};

void* ClockThread(void* arg) {
    if (arg == NULL) {
        g_clockStatus = -1;
        sem_post(&g_clockInitSem);
        std::cout << "Couldn't start clock thread!" << std::endl;
        return nullptr;
    }
    g_clockStatus = 1;
    sem_post(&g_clockInitSem);

    CLOCK_STATE state = BEFORE_OPENED;

    SimulationData* simulationData = (SimulationData*)(arg);
    simulationData->simulationTime = 0;
    while (1) {
        usleep(r_MICROSECOND_COUNTER_SLEEP_TIME);
        simulationData->simulationTime++;
        switch (state) {
        case BEFORE_OPENED:
            if (simulationData->simulationTime >= TIME_START) {
                simulationData->isOpen = true;
                simulationData->hasStarted = true;
                state = OPENED;
            }
            break;
        case OPENED:
            if (simulationData->simulationTime >= TIME_END) {
                simulationData->isOpen = false;
                state = AFTER_CLOSING;
                kill(getpid(), SIGINT);
            }
            break;
        default:
            break;
        }
    }

    return nullptr;
}