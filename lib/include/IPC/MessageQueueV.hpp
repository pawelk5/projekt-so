#include <sys/ipc.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/msg.h>
#include <stdint.h>
#include <unistd.h>
#include <functional>
#include <cerrno>
#include <stdexcept>
#include <fcntl.h>

/// Message queue (SystemV) class template
/// Automatically handles removing message queues
/// Provides methods to send and receive messages of type MessageType
template<class MessageType>
class MessageQueueV {
public:
    MessageQueueV()
        :m_msqID(-1), m_owner(false)
    {}

    ~MessageQueueV() {
        CloseMessageQueue();
    }

    /// Creates or attaches message queue
    /// \param create creates message queue structure
    bool OpenMessageQueue(const std::string& msgPath, int msgKey, bool create, int perms = 0600, const std::function<bool()>& errorHandler = [] { return false; }) {
        if (m_msqID >= 0)
            CloseMessageQueue();
        int key;
        if ( (key = ftok(msgPath.c_str(), msgKey)) == -1 ){
            perror("ftok (msgget) error");
            throw std::runtime_error("Couldn't generate message queue key!");
            return false;
        }

        m_msqID = msgget(key, (create ? O_CREAT | O_EXCL : 0) | 0600);
        if (m_msqID == -1) {
            perror("msgget error");
            throw std::runtime_error("Couldn't create message queue (sysv)!");
            return false;
        }

        return true;
    }

    bool CloseMessageQueue() {
        if (!m_owner)
            return false;

        if (msgctl(m_msqID, IPC_RMID, NULL) == -1) {
            perror("mq_open error");
            // STOP ON ERROR
            // kill(getpid(), SIGSTOP);
            throw std::runtime_error("Couldn't close message queue (sysv)!");
            return false;
        }

        return true;
    }

private:
    int m_msqID;
    bool m_owner;
};