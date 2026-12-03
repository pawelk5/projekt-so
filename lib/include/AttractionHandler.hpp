#pragma once
#include "IPC/SemaphoreArray.hpp"
#include <map>

struct __AttractionHandlerClientData {
    bool hasChild;
    bool fromPark; /// Only used with restaurant
};

struct AttractionHandlerData {
    Semaphore leaveSemaphore;
    int maxCientCount;

    int attractionDuration;
    bool isRestaurant;
};


class AttractionHandler {
public:
    AttractionHandler(const AttractionHandlerData& param);
    ~AttractionHandler();

    bool RemoveClient(pid_t pid);
    int GetAttractionFinishTime();

    bool Finished(int simulationTime);
    bool AddClient(pid_t pid, bool hasChild, bool fromPark = true);
    int GetClientCount();

    void StartAttraction(int simulationTime);
    bool IsEmpty();

    void ReleaseClients();

    AttractionHandler(const AttractionHandler&) = delete;
    AttractionHandler& operator= (const AttractionHandler&) = delete;
    
    const AttractionHandlerData& GetHandlerData();

    const std::map<pid_t, __AttractionHandlerClientData>& GetClientList();

private:
    std::map<pid_t, __AttractionHandlerClientData> m_clientList;
    AttractionHandlerData m_data;
    int m_finishTime;
    bool m_started;

    bool m_released;
};