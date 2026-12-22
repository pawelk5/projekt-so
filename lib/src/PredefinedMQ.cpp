#include "PredefinedMQ.hpp"
#include "Config/Config.hpp"
#include "IPC/MessageQueue.hpp"
#include "MessageTypes/AttractionMQ.hpp"
#include "MessageTypes/ClientMQ.hpp"
#include "MessageTypes/LoggerMQ.hpp"
#include "MessageTypes/RestaurantMQ.hpp"
#include <string>

RegisterMQ GetRegisterMQ(pid_t cashierPID, bool cashier, const std::function<bool()>& errorHandler, bool blocking) {
    RegisterMQ t_mq = std::make_shared<MessageQueue<RegisterMQMessage>>();
    MessageQueueParams t_params;
    t_params.blocking = blocking;
    t_params.create = cashier;
    t_params.msqName = std::to_string(cashierPID) + "-register";
    t_params.maxMsgCount = DEFAULT_MAX_MSQ_SIZE;

    if (!t_mq->OpenMessageQueue(t_params, errorHandler))
        return nullptr;
    return t_mq;
}

LoggerMQ GetLoggerMQ(pid_t loggerPID, bool logger, const std::function<bool()>& errorHandler) {
    LoggerMQ t_mq = std::make_shared<MessageQueue<LoggerMQMessage>>();
    MessageQueueParams t_params;
    t_params.blocking = true;
    t_params.create = logger;
    t_params.msqName = std::to_string(loggerPID) + "-logger";
    t_params.maxMsgCount = DEFAULT_MAX_MSQ_SIZE;

    if (!t_mq->OpenMessageQueue(t_params, errorHandler))
        return nullptr;
    return t_mq;
}

AttractionMQ GetAttractionMQ(pid_t attractionPID, bool worker, const std::function<bool()>& errorHandler, bool blocking) {
    AttractionMQ t_mq = std::make_shared<MessageQueue<AttractionMQMessage>>();
    MessageQueueParams t_params;
    t_params.blocking = true;
    t_params.create = worker;
    t_params.msqName = std::to_string(attractionPID) + "-attraction";
    t_params.maxMsgCount = DEFAULT_MAX_MSQ_SIZE;

    if (!t_mq->OpenMessageQueue(t_params, errorHandler))
        return nullptr;
    return t_mq;
}

RestaurantMQ GetRestaurantMQ(pid_t restaurantPID, bool worker, const std::function<bool()>& errorHandler, bool blocking) {
    RestaurantMQ t_mq = std::make_shared<MessageQueue<RestaurantMQMessage>>();
    MessageQueueParams t_params;
    t_params.blocking = true;
    t_params.create = worker;
    t_params.msqName = std::to_string(restaurantPID) + "-restaurant";
    t_params.maxMsgCount = DEFAULT_MAX_MSQ_SIZE;

    if (!t_mq->OpenMessageQueue(t_params, errorHandler))
        return nullptr;
    return t_mq;
}

ClientMQ __GetClientMQ(pid_t clientPID, bool client, const std::function<bool()>& errorHandler, const std::string& suffix) {
    ClientMQ t_mq = std::make_shared<MessageQueue<ClientMQMessage>>();
    MessageQueueParams t_params;
    t_params.blocking = false;
    t_params.create = client;
    t_params.msqName = std::to_string(clientPID) + "-client" + suffix;
    t_params.maxMsgCount = DEFAULT_MIN_MSQ_SIZE;

    if (!t_mq->OpenMessageQueue(t_params, errorHandler))
        return nullptr;
    return t_mq;
}

ClientMQ GetClientParkMQ(pid_t clientPID, bool client, const std::function<bool()>& errorHandler) {
    return __GetClientMQ(clientPID, client, errorHandler, "-park");
}

ClientMQ GetClientAttractionMQ(pid_t clientPID, short attractionID, bool client, const std::function<bool()>& errorHandler) {
    return __GetClientMQ(clientPID, client, errorHandler, "-attraction-" + std::to_string(attractionID + 1));
}

ClientMQ GetClientRestaurantMQ(pid_t clientPID, bool client, const std::function<bool()>& errorHandler) {
    return __GetClientMQ(clientPID, client, errorHandler, "-restaurant");
}