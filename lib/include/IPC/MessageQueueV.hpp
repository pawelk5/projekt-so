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
#include <memory>


/// Message queue (SystemV) class template
/// Automatically handles removing message queues
/// Provides methods to send and receive messages of type MessageType
template<class MessageType>
class MessageQueueV {
private:
    struct __MessageWrapper {
        long mtype;
        MessageType message;
    };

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

    /// Receive message using message queue
    /// \param retryOnInterrupt if the function is interrupted by a signal the function will retry to receive the message
    /// \param mtype message type
    /// \param nowait dont wait if cant receive message
    /// \returns pointer to message or nullptr if interrupted
    /// \throws if error occurs while receiving a message
    std::shared_ptr<MessageType> ReceiveMessage(bool retryOnInterrupt = true, int mtype = 0, bool nowait = false) {
        if (m_msqID == -1)
            return nullptr;

        auto dst = std::make_shared<MessageType>();
        int result = 0;
        do {
            result = msgrcv(m_msqID, (char*)(&(*dst)), sizeof(MessageType), mtype, (nowait ? IPC_NOWAIT : NULL));
        } while (retryOnInterrupt && result == -1 && errno == EINTR);

        if (result == -1){
            if (errno == EINTR || errno == ENOMSG)
                return nullptr;
            else {
                perror("msgrcv error");
                throw std::runtime_error("Couldn't receive message!");
            }
        }

        return dst;
    }

    /// Send message using message queue
    /// \param msg message to be sent
    /// \param errorHandler function that allows to additionally handle certain errors. the function should return false if it fails to handle any error
    /// \param retryOnInterrupt if the function is interrupted by a signal the function will retry to send the message
    /// \param mtype message type
    /// \param nowait dont wait if cant send message
    /// \returns false if message queue is not initialized or interrupted or message was handled by errorHandler
    /// \throws if error occurs while sending a message and is not handled by errorHandler
    bool SendMessage(const MessageType& msg, const std::function<bool()>& errorHandler, bool retryOnInterrupt = true, int mtype = 0, bool nowait = false) {
        if (m_msqID == -1)
            return false;

        int result = 0;
        __MessageWrapper message = {
            mtype,
            msg
        };

        do {
            result = msgsnd(m_msqID, (char*)(&message), sizeof(message) - sizeof(long), (nowait ? IPC_NOWAIT : NULL));
        } while (retryOnInterrupt && result == -1 && errno == EINTR);

        if (result != -1) 
            return true;

        if (errno == EAGAIN || errno == ETIMEDOUT || errno == EINTR)
            return false;

        if (errorHandler())
            return false;

        perror("mq_send/mq_timedsend error");
        throw std::runtime_error("Couldn't send message!");

        return false;
    }

    /// Send message using message queue
    /// \param msg message to be sent
    /// \param errorHandler function that allows to additionally handle certain errors. the function should return false if it fails to handle any error
    /// \param retryOnInterrupt if the function is interrupted by a signal the function will retry to send the message
    /// \param mtype message type
    /// \param nowait dont wait if cant send message
    /// \returns false if message queue is not initialized or interrupted or message was handled by errorHandler
    /// \throws if error occurs while sending a message
    bool SendMessage(const MessageType& msg, bool retryOnInterrupt = true, int mtype = 0, bool nowait = false) {
        return SendMessage(msg, [] { return false; }, retryOnInterrupt, mtype, nowait);
    }

private:
    int m_msqID;
    bool m_owner;
};