#include "MainProc.hpp"
#include "Config/Config.hpp"
#include "LoggerService/LoggerService.hpp"
#include "ClockService/ClockService.hpp"
#include "SimulationData.hpp"
#include "IPC/Signal.hpp"
#include "Utils.hpp"
#include <csignal>
#include <cstdint>
#include <fcntl.h>
#include <iostream>
#include <pthread.h>
#include <stdexcept>
#include <sys/types.h>
#include <semaphore.h>
#include <unistd.h>

extern int g_loggerStatus;
extern int g_clockStatus;

static volatile bool paused = false;

void SigintAction(int sig) {
    MainProc::Get().HandleSigint();
}

void Sigusr1Action(int sig) {
    MainProc::Get().HandleSigusr1();
}

void Sigusr2Action(int sig) {
    MainProc::Get().HandleSigusr2();
}

void MainProc::HandleSigint() {
    m_sharedMemory->GetSemLock().Execute([this]() {
        if (m_sharedMemory->GetData()->state != SimulationState::TIMED_CLOSING)
            m_sharedMemory->GetData()->state = SimulationState::EVAC;
    });

    kill(m_sharedMemory->GetData()->cashierPID, SIGUSR1);
    kill(m_sharedMemory->GetData()->attractionPID.at(RESTAURANT_INDEX), SIGINT);
    pOpenAllLoopSemaphores();
}

void MainProc::HandleSigusr1() {
    m_pauseSemaphore->SetValue(0);
    paused = true;
}

void MainProc::HandleSigusr2() {
    m_pauseSemaphore->SetValue(1);
}

MainProc::MainProc() { ; }
MainProc::~MainProc() { ; }

MainProc& MainProc::Get() {
    static MainProc app;
    return app;
}

void MainProc::Run() {
    while (m_sharedMemory->GetData()->state <= SimulationState::OPEN) {
        CreateProcess("park-client");
        usleep(RandomInt(CLIENT_SPAWN_TIME_MIN, CLIENT_SPAWN_TIME_MAX));
        if (paused)
            m_pauseSemaphore->Wait();
        paused = false;
    }
}

void MainProc::pInitImpl() {
    CreateSignalHandler(SIGINT, SigintAction);
    CreateSignalHandler(SIGTERM, SigintAction);

    CreateSignalHandler(SIGUSR1, Sigusr1Action);
    CreateSignalHandler(SIGUSR2, Sigusr2Action);

    if (signal(SIGCHLD, SIG_IGN) == SIG_ERR)
        throw std::runtime_error("Couldn't ignore sigchld signal!");

    m_sharedMemory->GetSemLock().Execute([this] {
        m_sharedMemory->GetData()->state = SimulationState::CLOSED;
        m_sharedMemory->GetData()->parkSize = PARK_SIZE;
        m_sharedMemory->GetData()->mainPID = getpid();
        m_sharedMemory->GetData()->simulationTime = 0;
    });

    pCreateLoggerThread();
    pCreateClockThread();

    m_pauseSemaphore = m_semaphoreArray->GetSemaphore((uint16_t) MainSemaphoreArray::MainPause);

    CreateProcess("park-cashier");
    CreateProcess("park-restaurant");

    for (int i = 0; i < ATTRACTION_COUNT - 1; i++) {
        CreateProcess("park-attraction");
    }

    pOpenAllLoopSemaphores();
}

void MainProc::pCloseImpl() {
    m_sharedMemory->GetSemLock().Execute([this]() {
        if (m_sharedMemory->GetData()->state <= SimulationState::OPEN)
            m_sharedMemory->GetData()->state = SimulationState::EVAC;
    });

    pOpenAllLoopSemaphores();
    while(wait(NULL) > 0) { ; }


    pthread_cancel(m_loggerThread);
    pthread_cancel(m_clockThread);
}

void MainProc::pOpenAllLoopSemaphores() {
    for (int id = (int)MainSemaphoreArray::CashierEvent; id <= (int)MainSemaphoreArray::RestaurantEvent; id++) {
        auto semaphore = m_semaphoreArray->GetSemaphore(id);
        semaphore->Signal();
    }
    
    m_pauseSemaphore->SetValue(1);
}

void MainProc::pCreateLoggerThread() {
    // init thread start semaphore
    sem_t g_loggerInitSem;
    if (sem_init(&g_loggerInitSem, 0, 0) == -1)
        throw std::runtime_error("Couldn't create logger init semaphore!");

    // init thread        
    pthread_create(&m_loggerThread, nullptr, LoggerThread, nullptr);
    if (!m_loggerThread)
        throw std::runtime_error("Couldn't create logger thread!");
    sem_wait(&g_loggerInitSem);
    sem_destroy(&g_loggerInitSem);
    if (g_loggerStatus < 1)
        throw std::runtime_error("Couldn't init logger thread!");
}

void MainProc::pCreateClockThread() {
    // init thread start semaphore
    sem_t g_clockInitSem;
    if (sem_init(&g_clockInitSem, 0, 0) == -1)
        throw std::runtime_error("Couldn't create clock init semaphore!");

    // init thread
    pthread_create(&m_clockThread, nullptr, ClockThread, m_sharedMemory->GetData());
    if (!m_clockThread)
        throw std::runtime_error("Couldn't create clock thread!");
    sem_wait(&g_clockInitSem);
    sem_destroy(&g_clockInitSem);
    if (g_loggerStatus < 1)
        throw std::runtime_error("Couldn't init clock thread!");    
}
