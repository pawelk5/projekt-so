#pragma once
#include <sys/types.h>
#include <array>
#include <memory>
#include "Config/Config.hpp"

template<class T>
class MessageQueue;

enum class ProcessRole {
    MAIN,
    CASHIER,
    ATTRACTION,
    RESTAURANT,
    CLIENT
};

enum class LogType {
    PROC_INFO,
    PROC_STATUS
};

struct LoggerMQMessage {
    pid_t senderPID;
    ProcessRole senderRole;
    LogType logType;
    
    int simulationTime;
    std::array<char, LOGGER_MESSAGE_MAX_LENGTH> message;
};

using LoggerMQ = std::shared_ptr<MessageQueue<LoggerMQMessage>>;