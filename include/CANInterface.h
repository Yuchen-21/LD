#ifndef CAN_INTERFACE_H
#define CAN_INTERFACE_H

#include "DataStructures.h"
#include "SystemConfig.h"
#include <string>
#include <memory>

namespace TrackedVehicleCAN {

/**
 * CAN通信接口类
 * 负责底层CAN总线通信，使用Linux SocketCAN
 */
class CANInterface {
public:
    CANInterface();
    ~CANInterface();
    
    // 禁用拷贝构造和赋值
    CANInterface(const CANInterface&) = delete;
    CANInterface& operator=(const CANInterface&) = delete;
    
    /**
     * 初始化CAN接口
     * @param interface_name CAN接口名称 (如 "can0")
     * @return 成功返回true，失败返回false
     */
    bool initialize(const std::string& interface_name);
    
    /**
     * 发送CAN消息
     * @param can_id CAN消息ID
     * @param data 数据指针
     * @param length 数据长度
     * @return 成功返回true，失败返回false
     */
    bool sendMessage(uint32_t can_id, const uint8_t* data, uint8_t length);
    
    /**
     * 接收CAN消息
     * @param can_id 接收到的CAN消息ID
     * @param data 接收数据缓冲区
     * @param length 接收到的数据长度
     * @param timeout_ms 超时时间(毫秒)
     * @return 成功返回true，失败返回false
     */
    bool receiveMessage(uint32_t& can_id, uint8_t* data, uint8_t& length, uint32_t timeout_ms = 1000);
    
    /**
     * 发送CAN消息结构体
     * @param message CAN消息结构体
     * @return 成功返回true，失败返回false
     */
    bool sendMessage(const CANMessage& message);
    
    /**
     * 接收CAN消息结构体
     * @param message 接收到的CAN消息结构体
     * @param timeout_ms 超时时间(毫秒)
     * @return 成功返回true，失败返回false
     */
    bool receiveMessage(CANMessage& message, uint32_t timeout_ms = 1000);
    
    /**
     * 关闭CAN接口
     */
    void close();
    
    /**
     * 检查接口是否已初始化
     * @return 已初始化返回true，否则返回false
     */
    bool isInitialized() const;
    
    /**
     * 获取最后的错误码
     * @return 错误码
     */
    CANError getLastError() const;
    
    /**
     * 获取错误描述
     * @param error 错误码
     * @return 错误描述字符串
     */
    static std::string getErrorDescription(CANError error);
    
private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace TrackedVehicleCAN

#endif // CAN_INTERFACE_H