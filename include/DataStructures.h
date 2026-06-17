#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <cstdint>
#include <chrono>

namespace TrackedVehicleCAN {

// 远程控制消息结构 
struct RemoteControlMessage {
    uint8_t remote_enable : 1;        // bit 0 使能
    uint8_t remote_emerSTOP : 1;      // bit 1 急停
    uint8_t remote_gear : 2;          // bit 2-3 档位
    uint8_t remote_mode : 2;          // bit 4-5 模式
    uint8_t remote_self_rotation : 1; // bit 6 自转
    uint8_t remote_self_destory : 1;  // bit 7 自毁模式
    uint16_t remote_spd_ctrl;         // bit 8-23 (m/s) 目标速度
    uint16_t remote_steer_ctrl;        // bit 24-39 目标角速度
    uint8_t remote_brk_ctrl;          // bit 40-47 (Mpa) 制动压力控制
    uint8_t remote_apu_enable : 1;    // bit 48 APU使能
    uint8_t reserved: 7;              // bit 49-55
    uint8_t remote_rolling : 8;       // bit 56-63 滚动
} __attribute__((packed));

// 反馈数据消息结构 
struct RemoteFeedbackMessage {
    uint8_t remote_feedback_READY : 1;     // bit 0 整车ready标识
    uint8_t reserved1 : 3;                 // bit 1-3
    uint16_t remote_feedback_Current : 10; // bit 4-13 (A) 当前电流
    uint16_t remote_feedback_Voltage : 10; // bit 14-23 (V) 当前电压
    uint8_t remote_feedback_SOC;           // bit 24-31 SOC
    uint16_t remote_feedback_spd_V : 10;    // bit 32-41 线速度
    uint16_t remote_feedback_Ang_V : 10;    // bit 42-51 角速度
    uint8_t remote_feedback_FaultLevel : 4; // bit 52-55 故障等级
    uint8_t remote_feedback_FaultCode;     // bit 56-63 故障代码
} __attribute__((packed));

// CAN消息封装结构
struct CANMessage {
    uint32_t can_id;
    uint8_t data_length;
    uint8_t data[8];
    std::chrono::system_clock::time_point timestamp;
    
    CANMessage() : can_id(0), data_length(0), timestamp(std::chrono::system_clock::now()) {
        for (int i = 0; i < 8; ++i) {
            data[i] = 0;
        }
    }
};

// 错误码定义
enum class CANError {
    SUCCESS = 0,
    INIT_FAILED,
    SEND_FAILED,
    RECEIVE_FAILED,
    TIMEOUT,
    INVALID_PARAMETER,
    INTERFACE_NOT_FOUND,
    SOCKET_ERROR
};

// 车辆状态枚举
// enum class VehicleGear {
//     PARK = 0,
//     FORWARD = 1,
//     NEUTRAL = 2,
//     REVERSE = 3
// };
enum class VehicleGear {
    NEUTRAL = 0,
    FORWARD = 1,
    REVERSE= 2,
    PARK= 3
};
enum class VehicleMode {
    NORMAL = 0,
    UWB = 1,
    AUTO = 2,
    SILENT = 3
};

enum class FaultLevel {
    NO_FAULT = 0,
    WARNING = 1,
    POWER_LOW = 2,
    DOWN = 3
};

} // namespace TrackedVehicleCAN

#endif // DATA_STRUCTURES_H