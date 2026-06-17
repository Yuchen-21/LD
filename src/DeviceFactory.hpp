#ifndef __DEVICE_FACTORY_HPP__
#define __DEVICE_FACTORY_HPP__

#include <cstdint>
#include <string>
#include <memory>
#include "base_macro.hpp"
#include "bean/UniProtoMsg.hpp"
#include "interface/VirtualInterface.hpp"

/**
 * ===============================================================================================
 * 层级 1: 底层协议层 (Low-level Protocol Layer)
 * ===============================================================================================
 * 使用 UniProtoMsg 作为统一协议帧报文，负责数据的序列化与反序列化。
 * 包含在 "bean/UniProtoMsg.hpp" 中。
 */

/**
 * ===============================================================================================
 * 层级 2: 设备接口层 (Device Interface Layer)
 * ===============================================================================================
 * 定义具体的设备实体索引 (Index)，以及设备代理(Proxy)和设备实体(Entity)的接口。
 * Proxy 用于发送命令到远端设备。
 * Entity 用于在本地处理接收到的命令。
 */

// 设备实体 Index 定义

// const int32_t AI_ALGORITHM_ENTITY       = 2;  // 公共算法组件
// const int32_t MOTION_CONTROL_ENTITY     = 3;  // 运动控制软件
// const int32_t PAYLOAD_CONTROL_ENTITY    = 4;  // 上装载荷软件
// const int32_t SENSOR_SS_ENTITY          = 5;  // 传感器子系统
// const int32_t APP_SS_ENTITY             = 6;  // 业务软件框架 (Backend App)
// const int32_t AUTOX_SS_ENTITY           = 7;  // 自动驾驶子系统
// const int32_t WEAPON_CONTROL_ENTITY     = 10; // 武器控制软件
// const int32_t BRAIN_CONTROL_ENTITY      = 11; // 大脑控制软件
// const int32_t SERVO_CONTROL_ENTITY      = 12; // 伺服控制软件


/**
 * @brief 设备代理基类 (Proxy): 负责构建请求并发送给设备实体
 */
class BaseProxy {
protected:
    int32_t self_index; // 自身设备索引 (Source)
    int32_t dest_index; // 目标设备索引 (Default Dest)

    // UniProtoMsgHead head_fixed;
    // UniProtoMsgTail tail_fixed;

public:
    /* 通信接口，由上层注入 */
    VirtualInterface* comms_intf = nullptr;

    /**
     * @brief 构造函数
     * @param self_index_ 自身设备索引 (Source)
     * @param dest_index_ 目标设备索引 (Proxy 代表的远程设备, Default Dest)
     */
    BaseProxy(int32_t self_index_, int32_t dest_index_) : self_index(self_index_), dest_index(dest_index_) {}
    ~BaseProxy() = default;

    int32_t getSelfIndex() const { return self_index; }
    void setSelfIndex(int32_t index) { self_index = index; }

    int32_t getDestIndex() const { return dest_index; }
    void setDestIndex(int32_t index) { dest_index = index; }

    // 6 类命令请求封装 (Proxy -> Entity)
    // dest: 如果为 0，则使用 dest_index；否则使用传入的 dest
    int32_t encaseActionRequest(int32_t cmd, int32_t op, CBP::request_action_t& reqbody, UniProtoMsg& outmsg);
    int32_t encaseQueryRequest(int32_t cmd, int32_t op, CBP::request_query_t& reqbody, UniProtoMsg& outmsg);
    int32_t encaseAutoRequest(int32_t cmd, int32_t op, CBP::request_auto_t& reqbody, UniProtoMsg& outmsg);
    int32_t encaseSpecRequest(int32_t cmd, int32_t op, CBP::request_spec_t& reqbody, UniProtoMsg& outmsg);
    int32_t encaseConfigRequest(int32_t cmd, int32_t op, CBP::request_config_t& reqbody, UniProtoMsg& outmsg);
    int32_t encaseTaskRequest(int32_t cmd, int32_t op, CBP::request_task_t& reqbody, UniProtoMsg& outmsg);

    // 响应解析
    int32_t parseActionResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_action_t& respbody);
    int32_t parseQueryResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_query_t& respbody);
    int32_t parseAutoResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_auto_t& respbody);
    int32_t parseSpecResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_spec_t& respbody);
    int32_t parseConfigResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_config_t& respbody);
    int32_t parseTaskResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_task_t& respbody);

    // 4 类实时响应解析 (Entity -> Proxy)
    int32_t parseHeartbeatRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& rtpfbody);
    int32_t parseSysinfoRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& rtpfbody);
    int32_t parseTargetRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& rtpfbody);
    int32_t parseLocationRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& rtpfbody);
};

/**
 * @brief 设备实体基类 (Entity): 负责接收请求并构建响应
 */
class BaseEntity {
protected:
    int32_t self_index; // 自身设备索引 (Entity 代表的本地设备)
    int32_t dest_index; // 目标设备索引 (Default Dest)

    int32_t curframe_src;
    int32_t curframe_dest;
    UniProtoMsgHead curframe_head;
    UniProtoMsgTail curframe_tail;
    
    VirtualInterface* comms_intf;
    
public:
    /**
     * @brief 构造函数
     * @param self_index_ 自身设备索引 (Entity 代表的本地设备)
     */
    BaseEntity(int32_t self_index_) : self_index(self_index_) {}
    ~BaseEntity() = default;

    int32_t getSelfIndex() const { return self_index; }
    void setSelfIndex(int32_t index) { self_index = index; }
    
    // 获取当前帧的来源和目的地
    int32_t getCurFrameSource() const { return curframe_src; }
    int32_t getCurFrameDest() const { return curframe_dest; }

    // 获取当前帧的头部和尾部
    UniProtoMsgHead& getCurFrameHead() { return curframe_head; }
    UniProtoMsgTail& getCurFrameTail() { return curframe_tail; }

    void setResult(int32_t resp_code, std::string result);

    // 请求解析 (验证 dest 是否为 self_index，并将来源存入 curframe_src，同时保存 head/tail)
    int32_t parseActionRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_action_t& reqbody);
    int32_t parseQueryRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_query_t& reqbody);
    int32_t parseAutoRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_auto_t& reqbody);
    int32_t parseSpecRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_spec_t& reqbody);
    int32_t parseConfigRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_config_t& reqbody);
    int32_t parseTaskRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_task_t& reqbody);

    // 6 类命令响应封装 (Entity -> Proxy)
    // 自动使用 curframe_src 作为目标地址 (dest)，并使用 curframe_tail 中的 resp_code
    int32_t encaseActionResponse(int32_t cmd, int32_t op, CBP::response_action_t& respbody, UniProtoMsg& outmsg);
    int32_t encaseQueryResponse(int32_t cmd, int32_t op, CBP::response_query_t& respbody, UniProtoMsg& outmsg);
    int32_t encaseAutoResponse(int32_t cmd, int32_t op, CBP::response_auto_t& respbody, UniProtoMsg& outmsg);
    int32_t encaseSpecResponse(int32_t cmd, int32_t op, CBP::response_spec_t& respbody, UniProtoMsg& outmsg);
    int32_t encaseConfigResponse(int32_t cmd, int32_t op, CBP::response_config_t& respbody, UniProtoMsg& outmsg);
    int32_t encaseTaskResponse(int32_t cmd, int32_t op, CBP::response_task_t& respbody, UniProtoMsg& outmsg);

    // 4 类实时响应封装 (Entity -> Proxy)
    // 自动使用 dest_index 或 curframe_src
    int32_t encaseHeartbeatRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg);
    int32_t encaseSysinfoRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg);
    int32_t encaseTargetRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg);
    int32_t encaseLocationRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg);
};


/*************************************************** 具体设备类 */
/* ai算法代理类 */
class AiAlgorithmProxy {
public:
    AiAlgorithmProxy(int32_t self_index_);
private:
    std::shared_ptr<BaseProxy> proxy;
};

/* ai算法实体类 */
class AiAlgorithmEntity {
public:
    AiAlgorithmEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};

enum class MotionChassisKind {
    DIFF,
    ACKERMANN,
    QUADRUPED,
    HUMANOID
};

enum class MotionCtrlMode : int32_t
{
    LEGGED = REQ_ACTION_MODELEGGED,
    WHEELED = REQ_ACTION_MODEWHEELED,
    WHEELED_HIGH = REQ_ACTION_MODEWHEELED_HIGH,
    AUTOGAIT = REQ_ACTION_MODEAUTOGAIT,
    WHEEL_LEGGED = REQ_ACTION_MODEWHEEL_LEGGED,
    WALKGMP = REQ_ACTION_WALKGMP,
    TURNGMP = REQ_ACTION_TURNGMP,
};

enum class VehicleGearMode : int32_t
{
    NEUTRAL = REQ_ACTION_SHIFT_N,
    FORWARD = REQ_ACTION_SHIFT_D,
    REVERSE = REQ_ACTION_SHIFT_R,
    PARK = REQ_ACTION_SHIFT_P
};


// enum class VehicleCtrlMode : int32_t
// {
//     //缺少宏替换
//     NORMAL = VEHICLE_CONTROL_MODE_NORMAL,
//     UWB = VEHICLE_CONTROL_MODE_UWB,
//     SILENT = VEHICLE_CONTROL_MODE_SILENT,
//     AUTO = VEHICLE_CONTROL_MODE_AUTO
// };

class MotionControlProxy {
public:
    MotionControlProxy(int32_t self_index_);
    void setChassisKind(MotionChassisKind kind) { chassis_kind = kind; }
    void setCommsInterface(VirtualInterface* intf) { proxy->comms_intf = intf; }

    /* 通用运动控制 */
    int32_t move(float vx, float vy, float wz);
    /* 启动 */
    int32_t start(void);
    /* 停止 */
    int32_t stop(void);
    int32_t emergencyStop(void);
    int32_t setGear(VehicleGearMode gear);

    /* 增程履带车专用 */
    // 设置档位
    // 设置普通/静默/UWB/自动模式
    int32_t setCtrlMode(int32_t mode,int32_t enable_flag);
    // 启用远程控制
    int32_t enableRemoteControl(int32_t enable);

    // 设置刹车压力
    int32_t setBrakePressure(float pressure);

    /* 四足机器狗专用 */
    /* 站立 */
    int32_t standUp(void);
    /* 坐下 */
    int32_t sitDown(void);
    /* 设置运控模式 */
    int32_t setCtrlMode(int32_t mode);
    /* 跳跃 */
    int32_t jump(void);
    /* 姿势调整 */
    int32_t poseAdjust(action_pose_mc_t pose);
    /* 站定 */
    int32_t standed(void);

    /* 人形机器人专用 */
    int32_t uplimbMove(std::string action_name);
    int32_t uplimbMove(std::string action_name, int32_t arm_type);
    int32_t neckMove(float pitch, float yaw);

private:
    std::shared_ptr<BaseProxy> proxy;
    MotionChassisKind chassis_kind = MotionChassisKind::DIFF;
}; 


class MotionControlEntity {
public:
    MotionControlEntity(int32_t self_index_);
20260310
    int32_t heartbeat(void);
private:
    std::shared_ptr<BaseEntity> entity;
};

class PayloadControlProxy {
public:
    PayloadControlProxy(int32_t self_index_);
private:
    std::shared_ptr<BaseProxy> proxy;
};

class PayloadControlEntity {
public:
    PayloadControlEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};

class SensorSsProxy {
public:
    SensorSsProxy(int32_t self_index_);
private:
    std::shared_ptr<BaseProxy> proxy;
};
class SensorSsEntity {
public:
    SensorSsEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};

class AppSsProxy {
public:
    AppSsProxy(int32_t self_index_);
private:
    std::shared_ptr<BaseProxy> proxy;
};
class AppSsEntity {
public:
    AppSsEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};

class AutoxSsProxy {
public:
    AutoxSsProxy(int32_t self_index_);
private:
    std::shared_ptr<BaseProxy> proxy;
};
class AutoxSsEntity {
public:
    AutoxSsEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};

class WeaponControlProxy {
public:
    WeaponControlProxy(int32_t self_index_);
    // 武器控制
    // int32_t shoot(int8_t type, int8_t mode, UniProtoMsg& msg);
    // int32_t set(int8_t insurance, int8_t load, UniProtoMsg& msg);

private:
    std::shared_ptr<BaseProxy> proxy;
};

class WeaponControlEntity {
public:
    WeaponControlEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};

class BrainControlProxy {
public:
    BrainControlProxy(int32_t self_index_);
private:
    std::shared_ptr<BaseProxy> proxy;
};

class BrainControlEntity {
public:
    BrainControlEntity(int32_t self_index_);
private:
    std::shared_ptr<BaseEntity> entity;
};


/**
 * @brief 设备工厂类
 */
#define DEFINE_DEVICE_FACTORY(DeviceName) \
class DeviceName##Factory { \
public: \
    static std::shared_ptr<DeviceName##Proxy> createProxy(int32_t self_index_); \
    static std::shared_ptr<DeviceName##Entity> createEntity(int32_t self_index_); \
};


DEFINE_DEVICE_FACTORY(AiAlgorithm)
DEFINE_DEVICE_FACTORY(MotionControl)
DEFINE_DEVICE_FACTORY(PayloadControl)
DEFINE_DEVICE_FACTORY(SensorSs)
DEFINE_DEVICE_FACTORY(AppSs)
DEFINE_DEVICE_FACTORY(AutoxSs)
DEFINE_DEVICE_FACTORY(WeaponControl)
DEFINE_DEVICE_FACTORY(BrainControl)


/**
 * ===============================================================================================
 * 层级 3: 装备聚合层 (Equipment Aggregation Layer)
 * ===============================================================================================
 * 定义具体的装备（如人形机器人、车辆等），聚合多个设备代理。
 */

/**
 * @brief 装备基类
 */
class Equipment {
protected:
    int32_t self_index; // 装备自身的索引
    std::shared_ptr<AiAlgorithmProxy>   ai_proxy;
    std::shared_ptr<MotionControlProxy> motion_proxy;
    std::shared_ptr<PayloadControlProxy> payload_proxy;
    std::shared_ptr<SensorSsProxy>      sensor_proxy;
    std::shared_ptr<AppSsProxy>         app_proxy;
    std::shared_ptr<AutoxSsProxy>       autox_proxy;
    std::shared_ptr<WeaponControlProxy> weapon_proxy;
    std::shared_ptr<BrainControlProxy>  brain_proxy;

public:
    Equipment(int32_t idx) : self_index(idx) {}
    virtual ~Equipment() = default;

    std::shared_ptr<AiAlgorithmProxy>   getAiAlgorithm() const { return ai_proxy; }
    std::shared_ptr<MotionControlProxy> getMotion() const { return motion_proxy; }
    std::shared_ptr<PayloadControlProxy> getPayload() const { return payload_proxy; }
    std::shared_ptr<SensorSsProxy>      getSensorSS() const { return sensor_proxy; }
    std::shared_ptr<AppSsProxy>         getAppSS() const { return app_proxy; }
    std::shared_ptr<AutoxSsProxy>       getAutoSS() const { return autox_proxy; }
    std::shared_ptr<WeaponControlProxy> getWeapon() const { return weapon_proxy; }
    std::shared_ptr<BrainControlProxy>  getBrain() const { return brain_proxy; }

    // 提供一个初始化通用组件的辅助函数，供子类调用
    void initCommonComponents();
};

/**
 * @brief 四足机器狗 (Quadruped Robot)
 */
class QuadrupedRobot : public Equipment {
public:
    QuadrupedRobot(int32_t idx);
};

/**
 * @brief 轮式车辆 (Wheeled Vehicle)
 */
class WheeledVehicle : public Equipment {
public:
    WheeledVehicle(int32_t idx);
};

/**
 * @brief 履带式车辆 (Tracked Vehicle)
 */
class TrackedVehicle : public Equipment {
public:
    TrackedVehicle(int32_t idx);
};

/**
 * @brief 链式机器人 (Chain Robot)
 */
class ChainRobot : public Equipment {
public:
    ChainRobot(int32_t idx);
};

/**
 * @brief 人形机器人装备 (Humanoid Robot)
 * 聚合了：武器、运动控制（上肢/下肢）、伺服控制、大脑、自动驾驶、后端App等代理
 */
class HumanoidRobot : public Equipment {
public:
    HumanoidRobot(int32_t idx);

};

#endif // __DEVICE_FACTORY_HPP__
