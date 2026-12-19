#include "ClientProc.hpp"
#include "Config/Config.hpp"
#include "MessageTypes/AttractionMQ.hpp"
#include "MessageTypes/ClientMQ.hpp"
#include "MessageTypes/RegisterMQ.hpp"
#include "PredefinedMQ.hpp"
#include "SimulationData.hpp"
#include "Utils.hpp"
#include <cerrno>
#include <cstdio>
#include <ctime>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <vector>


int ClientProc::pEnterAttraction(int attractionID) {
    AttractionMQMessage enterMsg;
    enterMsg.mType = AttractionMessageType::ENTER_ATTRACTION;
    enterMsg.senderPID = getpid();
    enterMsg.content = EnterAttraction{ .hasChild=m_data.hasChild, .personData=m_data.personData, .childData=m_data.childData };

    if (!pGetAttractionMQ(attractionID, false))
        return -1;

    if (!pSendAttractionMQMessage(enterMsg, true))
        return -1;
    
    m_semaphoreArray->GetSemaphore((uint16_t)MainSemaphoreArray::AttractionEvent1 + attractionID)->Signal();

    auto msg = m_clientQueue->ReceiveMessage(true, r_CLIENT_MQ_TIMEOUT);
    if (!msg)
        return -1;

    if (msg->mType != ClientMessageType::ATTRACTION_ENTRY_PERMIT)
        return -1;

    auto reply = std::get<AttractionEntryPermit>(msg->content);

    if (!reply.allowed)
        return -1;

    ClientMQMessage ackMsg;
    ackMsg.content = EmptyMessage{};
    ackMsg.senderPID = getpid();
    ackMsg.mType = ClientMessageType::ACK;
    if (!m_clientQueue->SendMessage(ackMsg))
        return -1;

    return reply.leaveSemaphoreID;
}

void ClientProc::pLeaveAttraction(int attractionID) {
    AttractionMQMessage exitMsg;
    exitMsg.mType = AttractionMessageType::EXIT_ATTRACTION;
    exitMsg.senderPID = getpid();
    exitMsg.content = EmptyMessage{ };

    if (!pGetAttractionMQ(attractionID, false))
        return;

    if (m_sharedMemory->GetData()->state <= SimulationState::OPEN) 
        return;

    bool result = pSendAttractionMQMessage(exitMsg, true);
    if (!result)
        pLogMessage("Wychodzi z atrakcji, nie mogl sie polaczyc z kolejka komunikatow pracownika!");
    m_semaphoreArray->GetSemaphore((uint16_t)MainSemaphoreArray::AttractionEvent1 + attractionID)->Signal();
}

void ClientProc::pVisitAttraction(int attractionID) {
    const auto ct_attractionConfig = AttractionConfig.at(attractionID);

    if (!pCreateAttractionReplyMQ((uint8_t)attractionID))
        return;

    auto semID = pEnterAttraction(attractionID);
    pRemoveAllMQs();

    if (semID != -1) {
        // klient w atrakcji
        int attractionTime;
        if (ct_attractionConfig.canLeave && RandomChance(0.1f))
            attractionTime = RandomInt(5, ct_attractionConfig.duration);
        else
            attractionTime = ct_attractionConfig.duration;
        auto attractionSem = m_semaphoreArray->GetSemaphore(semID);
        int enterTime = m_sharedMemory->GetData()->simulationTime;


        pLogMessage("Klient wchodzi do atrakcji " + std::to_string(attractionID));
        float timeout = ct_attractionConfig.canLeave ? (float)attractionTime * r_SIMULATION_MINUTE_DURATION : -1.f;
        //timeout *= r_SIMULATION_MINUTE_DURATION;

        auto waitResult = attractionSem->Wait(1, false, false, timeout);
        if (!waitResult) {
            if (m_evac) {
                pLogMessage("Klient wychodzi z atrakcji " + std::to_string(attractionID) + " (ewakuacja)");
                return;
            }
            else if (errno == EINTR || errno == EAGAIN) {
                pLogMessage("Klient wychodzi z atrakcji " + std::to_string(attractionID) + " (timeout/interrupt) - przed czasem");
                pLeaveAttraction(attractionID);
            }
        }
        else
            pLogMessage("Klient wychodzi z atrakcji " + std::to_string(attractionID) + " (semop) - zgodnie z czasem");
    }
}
