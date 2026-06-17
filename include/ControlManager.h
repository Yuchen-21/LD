#ifndef CONTROL_MANAGER_H
#define CONTROL_MANAGER_H

#include "DataStructures.h"
#include "SystemConfig.h"
#include "CANInterface.h"
#include "ProtocolParser.h"
#include <memory>
#include <mutex>

namespace TrackedVehicleCAN {

/**
 * 车辆初始化配置结构
 * 用于批量设置车辆的基本配置参数
 */
struct VehicleInitConfig {
    bool remote_enable;
    VehicleMode mode;
    VehicleGear gear;
    bool apu_enable;
    
    // 默认构造函数：远程使能 + UWB模式 + D档
    VehicleInitConfig() 
        : remote_enable(true)
        , mode(VehicleMode::UWB)
        , gear(VehicleGear::FORWARD)
        , apu_enable(false) {}
    
    VehicleInitConfig(bool enable, VehicleMode m, VehicleGear g, bool apu = false)
        : remote_enable(enable)
        , mode(m)
        , gear(g)
        , apu_enable(apu) {}
};

/**
 * 控制指令管理器类
 * 负责处理远程控制消息的生成和发送
 */
class ControlManager {
public:
    explicit ControlManager(std::shared_ptr<CANInterface> can_interface);
    ~ControlManager();
    
    // 禁用拷贝构造和赋值
    ControlManager(const ControlManager&) = delete;
    ControlManager& operator=(const ControlManager&) = delete;
    
    /**
     * 初始化控制管理器
     * @param config 系统配置
     * @return 成功返回true，失败返回false
     */
    bool initialize(const SystemConfig& config);
    

    
    /**
     * 发送远程使能指令
     * @param enable 使能标志
     * @return 成功返回true，失败返回false
     */
    bool sendRemoteEnable(bool enable);
    
    /**
     * 发送紧急停止指令
     * @return 成功返回true，失败返回false
     */
    bool sendEmergencyStop();
    
    /**
     * 发送速度控制指令
     * @param speed 速度值 (m/s)
     * @return 成功返回true，失败返回false
     */
    bool sendSpeedControl(float speed);
    
    /**
     * 发送转向控制指令
     * @param steer 转向角速度 (rad/s)
     * @return 成功返回true，失败返回false
     */
    bool sendSteerControl(float steer);
    
    /**
     * 发送制动控制指令
     * @param brake_pressure 制动压力 (Mpa * 10)
     * @return 成功返回true，失败返回false
     */
    bool sendBrakeControl(uint8_t brake_pressure);
    
    /**
     * 设置档位
     * @param gear 档位
     * @return 成功返回true，失败返回false
     */
    bool setGear(VehicleGear gear);
    
    /**
     * 设置模式
     * @param mode 模式
     * @return 成功返回true，失败返回false
     */
    bool setMode(VehicleMode mode);
    
    /**
     * 设置自转模式
     * @param enable 自转使能
     * @return 成功返回true，失败返回false
     */
    bool setSelfRotation(bool enable);
    
    /**
     * 批量设置车辆初始化配置（推荐用于启动初始化）
     * 该方法一次性设置远程使能、模式、档位，避免多次发送导致的中间状态
     * @param config 初始化配置结构
     * @return 成功返回true，失败返回false
     */
    bool setVehicleConfig(const VehicleInitConfig& config);
    
     /**
     * 发送完整控制消息
     * @param control_msg 控制消息结构体
     * @return 成功返回true，失败返回false
     */
    bool sendControlMessage(const RemoteControlMessage& control_msg);
    
    /**
     * 获取当前控制状态
     * @return 当前控制消息
     */
    RemoteControlMessage getCurrentControlState() const;
    

    
    /**
     * 获取最后的错误码
     * @return 错误码
     */
    CANError getLastError() const;


    /**
     * 发送当前控制消息
     * @return 成功返回true，失败返回false
     */
    bool sendCurrentControlMessage();
    
private:

    
    std::shared_ptr<CANInterface> can_interface_;
    SystemConfig config_;
    RemoteControlMessage current_control_msg_;
    
    mutable std::mutex control_msg_mutex_;
    
    CANError last_error_;
};

} // namespace TrackedVehicleCAN

#endif // CONTROL_MANAGER_H