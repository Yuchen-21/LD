#ifndef FEEDBACK_PROCESSOR_H
#define FEEDBACK_PROCESSOR_H

#include "DataStructures.h"
#include "SystemConfig.h"
#include "CANInterface.h"
#include "ProtocolParser.h"
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <functional>

namespace TrackedVehicleCAN {

/**
 * 反馈数据处理器类
 * 负责解析车辆状态反馈消息
 */
class FeedbackProcessor {
public:
    // 反馈数据回调函数类型
    using FeedbackCallback = std::function<void(const RemoteFeedbackMessage&)>;
    
    explicit FeedbackProcessor(std::shared_ptr<CANInterface> can_interface);
    ~FeedbackProcessor();
    
    // 禁用拷贝构造和赋值
    FeedbackProcessor(const FeedbackProcessor&) = delete;
    FeedbackProcessor& operator=(const FeedbackProcessor&) = delete;
    
    /**
     * 初始化反馈处理器
     * @param config 系统配置
     * @return 成功返回true，失败返回false
     */
    bool initialize(const SystemConfig& config);
    
    /**
     * 启动反馈处理器
     * @return 成功返回true，失败返回false
     */
    bool start();
    
    /**
     * 停止反馈处理器
     */
    void stop();
    
    /**
     * 获取系统就绪状态
     * @return 就绪返回true，否则返回false
     */
    bool getReadyStatus() const;
    
    /**
     * 获取电流反馈
     * @return 电流值 (A)
     */
    int16_t getCurrentFeedback() const;
    
    /**
     * 获取电压反馈
     * @return 电压值 (V)
     */
    uint16_t getVoltageFeedback() const;
    
    /**
     * 获取SOC反馈
     * @return SOC值 (%)
     */
    uint8_t getSOCFeedback() const;
    
    /**
     * 获取线速度
     * @return 线速度
     */
    float getSpeed() const;
    
    /**
     * 获取角速度
     * @return 角速度
     */
    float getAngularVelocity() const;
    
    /**
     * 获取故障等级
     * @return 故障等级
     */
    FaultLevel getFaultLevel() const;
    
    /**
     * 获取故障代码
     * @return 故障代码
     */
    uint8_t getFaultCode() const;
    
    /**
     * 获取最新的反馈消息
     * @return 反馈消息结构体
     */
    RemoteFeedbackMessage getLatestFeedback() const;
    
        
    /**
     * 设置反馈数据回调函数
     * @param callback 回调函数
     */
    void setFeedbackCallback(const FeedbackCallback& callback);

    /**
     * 检查反馈数据是否有效
     * @return 有效返回true，否则返回false
     */
    bool isFeedbackValid() const;
    
    /**
     * 获取最后接收时间
     * @return 最后接收时间戳
     */
    std::chrono::system_clock::time_point getLastReceiveTime() const;
    
    /**
     * 检查处理器是否运行中
     * @return 运行中返回true，否则返回false
     */
    bool isRunning() const;
    
    /**
     * 获取接收消息计数
     * @return 接收消息计数
     */
    uint64_t getReceiveCount() const;
    
    /**
     * 获取错误消息计数
     * @return 错误消息计数
     */
    uint64_t getErrorCount() const;
    
    /**
     * 重置统计计数
     */
    void resetCounters();
    
    /**
     * 获取最后的错误码
     * @return 错误码
     */
    CANError getLastError() const;
    
    /**
     * 设置接收超时时间
     * @param timeout_ms 超时时间(毫秒)
     */
    void setReceiveTimeout(uint32_t timeout_ms);
    
private:
    /**
     * 接收线程函数
     */
    void receiveThreadFunction();
    
    /**
     * 处理接收到的反馈消息
     * @param message CAN消息
     */
    void processFeedbackMessage(const CANMessage& message);
    
    std::shared_ptr<CANInterface> can_interface_;
    SystemConfig config_;
    RemoteFeedbackMessage latest_feedback_;
    
    std::atomic<bool> running_;
    std::atomic<bool> feedback_valid_;
    std::atomic<uint32_t> receive_timeout_ms_;
    std::atomic<uint64_t> receive_count_;
    std::atomic<uint64_t> error_count_;
    
    mutable std::mutex feedback_mutex_;
    std::thread receive_thread_;
    
    FeedbackCallback feedback_callback_;
    std::chrono::system_clock::time_point last_receive_time_;
    
    CANError last_error_;
};

} // namespace TrackedVehicleCAN

#endif // FEEDBACK_PROCESSOR_H