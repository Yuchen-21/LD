#include "ControlManager.h"
#include "ProtocolParser.h"
#include <cstring>

namespace TrackedVehicleCAN {

ControlManager::ControlManager(std::shared_ptr<CANInterface> can_interface)
    : can_interface_(can_interface)
    , last_error_(CANError::SUCCESS) {
    // 初始化控制消息为默认值
    std::memset(&current_control_msg_, 0, sizeof(current_control_msg_));
}

ControlManager::~ControlManager() {
}

bool ControlManager::initialize(const SystemConfig& config) {
    config_ = config;
    last_error_ = CANError::SUCCESS;
    return true;
}



bool ControlManager::sendRemoteEnable(bool enable) {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_enable = enable ? 1 : 0;
    return sendCurrentControlMessage();
}

bool ControlManager::sendEmergencyStop() {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_emerSTOP = 1;
    current_control_msg_.remote_enable = 0;
    current_control_msg_.remote_spd_ctrl = 0;
    return sendCurrentControlMessage();
}

// bool ControlManager::sendSpeedControl(float speed) {
//     // 安全检查：速度字段是无符号的，必须非负
//     if (speed < 0.0f) {
//         // 这是第二层保护，理论上不应该走到这里
//         last_error_ = CANError::INVALID_PARAMETER;
//         return false;
//     }
    
//     // 量化速度
//     uint16_t speed_q = (uint16_t)(speed * Constants::SPEED_FACTOR);
    
//     std::lock_guard<std::mutex> lock(control_msg_mutex_);
//     current_control_msg_.remote_spd_ctrl = speed_q;
//     return sendCurrentControlMessage();
// }

// bool ControlManager::sendSteerControl(float steer) {
//     // 量化角速度
//     uint16_t steer_q = (uint16_t)((steer - Constants::STEER_CONTROL_OFFSET)* Constants::STEER_FACTOR);
//     std::lock_guard<std::mutex> lock(control_msg_mutex_);
//     current_control_msg_.remote_steer_ctrl = steer_q;
//     return sendCurrentControlMessage();
// }
bool ControlManager::sendSpeedControl(float speed) {
    VehicleGear target_gear = VehicleGear::PARK;
    float speed_abs = 0.0f;
    // 1. 解析档位和速度大小
    if (speed > 0.001f) {
        target_gear = VehicleGear::FORWARD;       // 前进档
        speed_abs = speed;          // 正数保持不变
    } else if (speed < -0.001f) {
        target_gear = VehicleGear::REVERSE;       // 倒档
        speed_abs = -speed;         // 负数取反变正数
    } else {
        target_gear = VehicleGear::PARK;       // 速度极小或是0，挂P档
        speed_abs = 0.0f;
    }
    if (speed_abs > Constants::MAX_LINEAR_SPD) speed_abs = Constants::MAX_LINEAR_SPD;
    // 量化速度
    uint16_t speed_q = (uint16_t)(speed_abs * Constants::SPEED_FACTOR);
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_gear = static_cast<uint8_t>(target_gear); // 设置档位
    current_control_msg_.remote_spd_ctrl = speed_q;
    return sendCurrentControlMessage();
}

bool ControlManager::sendSteerControl(float steer) {
    // 公式展开为: (steer + 0.8) * 100
    float raw_val = (steer - Constants::STEER_CONTROL_OFFSET) * Constants::STEER_FACTOR;
    raw_val = std::max(0.0f, std::min(65535.0f, raw_val));
    // 强制限制在0-65535之间
    uint16_t steer_q = (uint16_t)raw_val;
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_steer_ctrl = steer_q;
    return sendCurrentControlMessage();
}
bool ControlManager::sendBrakeControl(uint8_t brake_pressure) {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_brk_ctrl = brake_pressure;
    return sendCurrentControlMessage();
}

bool ControlManager::setGear(VehicleGear gear) {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_gear = static_cast<uint8_t>(gear);
    return sendCurrentControlMessage();
}

bool ControlManager::setMode(VehicleMode mode) {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_mode = static_cast<uint8_t>(mode);
    return sendCurrentControlMessage();
}

bool ControlManager::setSelfRotation(bool enable) {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_.remote_self_rotation = enable ? 1 : 0;
    return sendCurrentControlMessage();
}

bool ControlManager::setVehicleConfig(const VehicleInitConfig& config) {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    
    // 批量修改配置参数（在内存中一次性完成）
    current_control_msg_.remote_enable = config.remote_enable ? 1 : 0;
    current_control_msg_.remote_mode = static_cast<uint8_t>(config.mode);
    current_control_msg_.remote_gear = static_cast<uint8_t>(config.gear);
    current_control_msg_.remote_apu_enable = config.apu_enable ? 1 : 0;
    
    // 确保其他控制字段保持安全状态
    current_control_msg_.remote_emerSTOP = 0;  // 不触发急停
    current_control_msg_.remote_self_rotation = 0;
    current_control_msg_.remote_self_destory = 0;
    
    // 一次性发送，避免中间状态
    return sendCurrentControlMessage();
}

bool ControlManager::sendControlMessage(const RemoteControlMessage& control_msg) {    
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    current_control_msg_ = control_msg;
    return sendCurrentControlMessage();
}

RemoteControlMessage ControlManager::getCurrentControlState() const {
    std::lock_guard<std::mutex> lock(control_msg_mutex_);
    return current_control_msg_;
}



CANError ControlManager::getLastError() const {
    return last_error_;
}



bool ControlManager::sendCurrentControlMessage() {
    if (!can_interface_ || !can_interface_->isInitialized()) {
        last_error_ = CANError::INIT_FAILED;
        return false;
    }
    
    uint8_t can_data[8];
    if (!ProtocolParser::encodeControlMessage(current_control_msg_, can_data)) {
        last_error_ = CANError::INVALID_PARAMETER;
        return false;
    }
    
    bool result = can_interface_->sendMessage(config_.control_can_id, can_data, 8);
    if (!result) {
        last_error_ = can_interface_->getLastError();
        return false;
    }
    
    last_error_ = CANError::SUCCESS;
    return true;
}

} // namespace TrackedVehicleCAN
