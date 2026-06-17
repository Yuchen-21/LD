#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

#include <string>
#include <cstdint>

namespace TrackedVehicleCAN {

// 系统配置参数结构
struct SystemConfig {
    std::string can_interface;     // CAN接口名称 (如 "can0")
    uint32_t control_can_id;       // 控制消息CAN ID
    uint32_t feedback_can_id;      // 反馈消息CAN ID
    uint32_t send_interval_ms;     // 发送间隔 (毫秒)
    uint32_t receive_timeout_ms;   // 接收超时 (毫秒)
    
    // 默认构造函数
    SystemConfig() 
        : can_interface("can0")
        , control_can_id(0x660)
        , feedback_can_id(0x680)
        , send_interval_ms(100)
        , receive_timeout_ms(1000) {
    }
    
    // 参数化构造函数
    SystemConfig(const std::string& interface, 
                uint32_t ctrl_id, 
                uint32_t fb_id,
                uint32_t send_interval = 100,
                uint32_t recv_timeout = 1000)
        : can_interface(interface)
        , control_can_id(ctrl_id)
        , feedback_can_id(fb_id)
        , send_interval_ms(send_interval)
        , receive_timeout_ms(recv_timeout) {
    }
};

// 常量定义
namespace Constants {
    // 默认CAN ID
    const uint32_t DEFAULT_CONTROL_CAN_ID = 0x660;
    const uint32_t DEFAULT_FEEDBACK_CAN_ID = 0x680;
    
    // 默认时间参数
    const uint32_t DEFAULT_SEND_INTERVAL_MS = 100;
    const uint32_t DEFAULT_RECEIVE_TIMEOUT_MS = 1000;
    
    // CAN消息长度
    const uint8_t CAN_MESSAGE_LENGTH = 8;
    
    // 量化换算关系
    const uint16_t SPEED_FACTOR = 10;
    const uint16_t STEER_FACTOR = 100;
    const float STEER_CONTROL_OFFSET = -0.8f;
    const float STEER_FEEDBACK_OFFSET = -5.0f;
    const float SPEED_FEEDBACK_OFFSET = -50.0f;
    const uint16_t CURRENT_FEEDBACK_OFFSET = -500;
    // 最大速度和角速度限制，单位：m/s和rad/s，最小线速度为0，最小角速度为-0.8rad/s
    // 不要把 MAX_ANGULAR_SPD 改大，除非同时修改 STEER_CONTROL_OFFSET
    static constexpr float MAX_LINEAR_SPD = 6.0;
    static constexpr float MAX_ANGULAR_SPD = 0.8; 
}

} // namespace TrackedVehicleCAN

#endif // SYSTEM_CONFIG_H