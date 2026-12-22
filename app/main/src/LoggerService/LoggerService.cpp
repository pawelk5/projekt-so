#include "LoggerService.hpp"
#include "Config/Config.hpp"
#include "File.hpp"
#include "MessageTypes/LoggerMQ.hpp"
#include "PredefinedMQ.hpp"
#include <array>
#include <cerrno>
#include <cstddef>
#include <exception>
#include <semaphore.h>
#include <pthread.h>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

extern sem_t g_loggerInitSem;
int g_loggerStatus = 0;
LoggerMQ logger_mq = nullptr;
std::array<File, 6> t_logFiles { };

void LoggerThreadCleanup(void* arg) {
    logger_mq = nullptr;
    for (auto& file : t_logFiles)
        file.Close();
}

void* LoggerThread(void* arg) {
    pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);

    pthread_cleanup_push(LoggerThreadCleanup, NULL);

    try {
        for (size_t i = 0; i < t_logFiles.size(); i++)
            t_logFiles.at(i).Open(logFileNames.at(i), LOGGER_FILE_FLAGS);
        logger_mq = GetLoggerMQ(getpid(), true);

        g_loggerStatus = 1;
        sem_post(&g_loggerInitSem);
    } catch (const std::exception& e) {
        g_loggerStatus = -1;
        sem_post(&g_loggerInitSem);
        logger_mq = nullptr;
        std::cerr << "Thread exception: " << e.what() << ", errno " << errno << std::endl;
        return nullptr;
    }

    try {
        while (true) {
            auto msg = logger_mq->ReceiveMessage();
            auto msgStr = CreateLogMessage(*msg);
            
            if (msg->logType == LogType::PROC_INFO) {
                if (!t_logFiles.at(1).Write(msgStr))
                    throw std::runtime_error("write error");

                continue;
            }

            if (!t_logFiles.at(0).Write(msgStr))
                throw std::runtime_error("write error");

            int log_file_index = (int)msg->senderRole + 1;

            if (msg->senderRole == ProcessRole::MAIN || log_file_index >= t_logFiles.size())
                continue;

            if (!t_logFiles.at(log_file_index).Write(msgStr))
                throw std::runtime_error("write error");
        }
    } catch (const std::exception& e) {
        g_loggerStatus = -1;
        logger_mq = nullptr;
        std::cerr << "Thread exception: " << e.what() << ", errno " << errno << std::endl;
        return nullptr;
    }

    pthread_cleanup_pop(1);
    return nullptr;
}