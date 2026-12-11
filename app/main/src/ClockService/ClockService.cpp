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

void* ClockThread(void* arg) {
    if (arg == NULL) {
        g_clockStatus = -1;
        sem_post(&g_clockInitSem);
        std::cout << "Couldn't start clock thread!" << std::endl;
        return nullptr;
    }
    g_clockStatus = 1;
    sem_post(&g_clockInitSem);

    SimulationData* simulationData = (SimulationData*)(arg);
    simulationData->simulationTime = 0;
    while (1) {
        usleep(r_MICROSECOND_COUNTER_SLEEP_TIME);
        simulationData->simulationTime++;
        switch (simulationData->state) {
        case SimulationState::CLOSED:
            if (simulationData->simulationTime >= TIME_START)
                simulationData->state = SimulationState::OPEN;
            
            break;
        case SimulationState::OPEN:
            if (simulationData->simulationTime >= TIME_END) {
                simulationData->state = SimulationState::TIMED_CLOSING;
                kill(getpid(), SIGINT);
            }
            break;
        default:
            break;
        }
    }

    return nullptr;
}