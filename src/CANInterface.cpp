#include "CANInterface.h"
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <poll.h>

namespace TrackedVehicleCAN {

// PIMPL实现类
class CANInterface::Impl {
public:
    Impl() : socket_fd_(-1), initialized_(false), last_error_(CANError::SUCCESS) {}
    
    ~Impl() {
        close();
    }
    
    bool initialize(const std::string& interface_name) {
        if (initialized_) {
            close();
        }
        
        // 创建CAN socket
        socket_fd_ = socket(PF_CAN, SOCK_RAW, CAN_RAW);
        if (socket_fd_ < 0) {
            last_error_ = CANError::SOCKET_ERROR;
            return false;
        }
        
        // 获取接口索引
        struct ifreq ifr;
        std::strncpy(ifr.ifr_name, interface_name.c_str(), IFNAMSIZ - 1);
        ifr.ifr_name[IFNAMSIZ - 1] = '\0';
        
        if (ioctl(socket_fd_, SIOCGIFINDEX, &ifr) < 0) {
            last_error_ = CANError::INTERFACE_NOT_FOUND;
            ::close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        // 绑定socket到CAN接口
        struct sockaddr_can addr;
        std::memset(&addr, 0, sizeof(addr));
        addr.can_family = AF_CAN;
        addr.can_ifindex = ifr.ifr_ifindex;
        
        if (bind(socket_fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            last_error_ = CANError::INIT_FAILED;
            ::close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        // 设置非阻塞模式
        int flags = fcntl(socket_fd_, F_GETFL, 0);
        if (flags < 0 || fcntl(socket_fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
            last_error_ = CANError::INIT_FAILED;
            ::close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        interface_name_ = interface_name;
        initialized_ = true;
        last_error_ = CANError::SUCCESS;
        return true;
    }
    
    bool sendMessage(uint32_t can_id, const uint8_t* data, uint8_t length) {
        if (!initialized_ || socket_fd_ < 0) {
            last_error_ = CANError::INIT_FAILED;
            return false;
        }
        
        if (length > 8) {
            last_error_ = CANError::INVALID_PARAMETER;
            return false;
        }
        
        struct can_frame frame;
        std::memset(&frame, 0, sizeof(frame));
        
        frame.can_id = can_id;
        frame.can_dlc = length;
        if (data && length > 0) {
            std::memcpy(frame.data, data, length);
        }
        // printf("send data %ld bytes\r\n", length);
        ssize_t bytes_sent = write(socket_fd_, &frame, sizeof(frame));
        if (bytes_sent != sizeof(frame)) {
            last_error_ = CANError::SEND_FAILED;
            return false;
        }
        
        last_error_ = CANError::SUCCESS;
        return true;
    }
    
    bool receiveMessage(uint32_t& can_id, uint8_t* data, uint8_t& length, uint32_t timeout_ms) {
        if (!initialized_ || socket_fd_ < 0) {
            last_error_ = CANError::INIT_FAILED;
            return false;
        }
        
        // 使用poll等待数据
        struct pollfd pfd;
        pfd.fd = socket_fd_;
        pfd.events = POLLIN;
        pfd.revents = 0;
        
        int poll_result = poll(&pfd, 1, static_cast<int>(timeout_ms));
        if (poll_result < 0) {
            last_error_ = CANError::RECEIVE_FAILED;
            return false;
        } else if (poll_result == 0) {
            last_error_ = CANError::TIMEOUT;
            return false;
        }
        
        struct can_frame frame;
        ssize_t bytes_received = read(socket_fd_, &frame, sizeof(frame));
        if (bytes_received != sizeof(frame)) {
            last_error_ = CANError::RECEIVE_FAILED;
            return false;
        }
        
        can_id = frame.can_id;
        length = frame.can_dlc;
        if (data && length > 0) {
            std::memcpy(data, frame.data, length);
        }
        
        last_error_ = CANError::SUCCESS;
        return true;
    }
    
    bool sendMessage(const CANMessage& message) {
        return sendMessage(message.can_id, message.data, message.data_length);
    }
    
    bool receiveMessage(CANMessage& message, uint32_t timeout_ms) {
        bool result = receiveMessage(message.can_id, message.data, message.data_length, timeout_ms);
        if (result) {
            message.timestamp = std::chrono::system_clock::now();
        }
        return result;
    }
    
    void close() {
        if (socket_fd_ >= 0) {
            ::close(socket_fd_);
            socket_fd_ = -1;
        }
        initialized_ = false;
    }
    
    bool isInitialized() const {
        return initialized_;
    }
    
    CANError getLastError() const {
        return last_error_;
    }
    
private:
    int socket_fd_;
    bool initialized_;
    std::string interface_name_;
    CANError last_error_;
};

// CANInterface实现
CANInterface::CANInterface() : pImpl(std::unique_ptr<Impl>(new Impl())) {
}

CANInterface::~CANInterface() {
}

bool CANInterface::initialize(const std::string& interface_name) {
    return pImpl->initialize(interface_name);
}

bool CANInterface::sendMessage(uint32_t can_id, const uint8_t* data, uint8_t length) {
    return pImpl->sendMessage(can_id, data, length);
}

bool CANInterface::receiveMessage(uint32_t& can_id, uint8_t* data, uint8_t& length, uint32_t timeout_ms) {
    return pImpl->receiveMessage(can_id, data, length, timeout_ms);
}

bool CANInterface::sendMessage(const CANMessage& message) {
    return pImpl->sendMessage(message);
}

bool CANInterface::receiveMessage(CANMessage& message, uint32_t timeout_ms) {
    return pImpl->receiveMessage(message, timeout_ms);
}

void CANInterface::close() {
    pImpl->close();
}

bool CANInterface::isInitialized() const {
    return pImpl->isInitialized();
}

CANError CANInterface::getLastError() const {
    return pImpl->getLastError();
}

std::string CANInterface::getErrorDescription(CANError error) {
    switch (error) {
        case CANError::SUCCESS:
            return "Success";
        case CANError::INIT_FAILED:
            return "Initialization failed";
        case CANError::SEND_FAILED:
            return "Send message failed";
        case CANError::RECEIVE_FAILED:
            return "Receive message failed";
        case CANError::TIMEOUT:
            return "Operation timeout";
        case CANError::INVALID_PARAMETER:
            return "Invalid parameter";
        case CANError::INTERFACE_NOT_FOUND:
            return "CAN interface not found";
        case CANError::SOCKET_ERROR:
            return "Socket error";
        default:
            return "Unknown error";
    }
}

} // namespace TrackedVehicleCAN