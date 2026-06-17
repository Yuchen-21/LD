#include "FeedbackProcessor.h"
#include "ProtocolParser.h"
#include "Log.h"
#include <chrono>
#include <thread>
#include <cstring>

namespace TrackedVehicleCAN {

FeedbackProcessor::FeedbackProcessor(std::shared_ptr<CANInterface> can_interface)
    : can_interface_(can_interface)
    , running_(false)
    , feedback_valid_(false)
    , receive_timeout_ms_(1000)
    , receive_count_(0)
    , error_count_(0)
    , last_error_(CANError::SUCCESS) {
    // 初始化反馈消息为默认值
    std::memset(&latest_feedback_, 0, sizeof(latest_feedback_));
}

FeedbackProcessor::~FeedbackProcessor() {
    stop();
}

bool FeedbackProcessor::initialize(const SystemConfig& config) {
    config_ = config;
    receive_timeout_ms_ = config.receive_timeout_ms;
    last_error_ = CANError::SUCCESS;
    return true;
}

bool FeedbackProcessor::start() {
    if (running_) {
        return true;
    }
    
    if (!can_interface_ || !can_interface_->isInitialized()) {
        last_error_ = CANError::INIT_FAILED;
        return false;
    }
    
    running_ = true;
    receive_thread_ = std::thread(&FeedbackProcessor::receiveThreadFunction, this);
    
    return true;
}

void FeedbackProcessor::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (receive_thread_.joinable()) {
        receive_thread_.join();
    }
}

bool FeedbackProcessor::getReadyStatus() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_ && (latest_feedback_.remote_feedback_READY == 1);
}

int16_t FeedbackProcessor::getCurrentFeedback() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_ ? (latest_feedback_.remote_feedback_Current + Constants::CURRENT_FEEDBACK_OFFSET) : 0;
}

uint16_t FeedbackProcessor::getVoltageFeedback() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_ ? latest_feedback_.remote_feedback_Voltage : 0;
}

uint8_t FeedbackProcessor::getSOCFeedback() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_ ? latest_feedback_.remote_feedback_SOC : 0;
}

float FeedbackProcessor::getSpeed() const {  
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    float speed = (latest_feedback_.remote_feedback_spd_V / (float)Constants::SPEED_FACTOR) + Constants::SPEED_FEEDBACK_OFFSET;
    return feedback_valid_ ? speed : 0.0f;
}

float FeedbackProcessor::getAngularVelocity() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    float angle_v = (latest_feedback_.remote_feedback_Ang_V / (float)Constants::STEER_FACTOR) + Constants::STEER_FEEDBACK_OFFSET;
    return feedback_valid_ ? angle_v : 0;
}

FaultLevel FeedbackProcessor::getFaultLevel() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_ ? static_cast<FaultLevel>(latest_feedback_.remote_feedback_FaultLevel) : FaultLevel::NO_FAULT;
}

uint8_t FeedbackProcessor::getFaultCode() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_ ? latest_feedback_.remote_feedback_FaultCode : 0;
}

RemoteFeedbackMessage FeedbackProcessor::getLatestFeedback() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return latest_feedback_;
}

void FeedbackProcessor::setFeedbackCallback(const FeedbackCallback& callback) {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    feedback_callback_ = callback;
}

bool FeedbackProcessor::isFeedbackValid() const {
    std::lock_guard<std::mutex> lock(feedback_mutex_);
    return feedback_valid_;
}

void FeedbackProcessor::setReceiveTimeout(uint32_t timeout_ms) {
    receive_timeout_ms_ = timeout_ms;
}

bool FeedbackProcessor::isRunning() const {
    return running_;
}

uint64_t FeedbackProcessor::getReceiveCount() const {
    return receive_count_;
}

uint64_t FeedbackProcessor::getErrorCount() const {
    return error_count_;
}

CANError FeedbackProcessor::getLastError() const {
    return last_error_;
}

void FeedbackProcessor::receiveThreadFunction() {
    CANMessage can_msg;
    
    LOG_INFO("FeedbackProcessor: Receive thread started, listening CAN ID: 0x%X", config_.feedback_can_id);
    
    while (running_) {
        bool received = can_interface_->receiveMessage(can_msg, receive_timeout_ms_);
        
        if (!received) {
            // 接收超时或错误
            CANError can_error = can_interface_->getLastError();
            if (can_error != CANError::TIMEOUT) {
                last_error_ = can_error;
                error_count_++;
                LOG_WARN_THROTTLE(5.0, "FeedbackProcessor: CAN receive error, error count: %lu", error_count_.load());
            }
            
            // Check timeout in receive loop
            continue;
        }
        
        // Print all received messages (for debugging)
        LOG_DEBUG_THROTTLE(1.0, "FeedbackProcessor: Received CAN message ID: 0x%X, length: %d", 
                           can_msg.can_id, can_msg.data_length);
        
        // Check if this is a feedback message
        if (can_msg.can_id == config_.feedback_can_id && can_msg.data_length == 8) {
            LOG_INFO_ONCE("FeedbackProcessor: First feedback message received, ID: 0x%X", can_msg.can_id);
            processFeedbackMessage(can_msg);
        }
    }
    
    LOG_INFO("FeedbackProcessor: Receive thread stopped");
}

void FeedbackProcessor::processFeedbackMessage(const CANMessage& can_msg) {
    RemoteFeedbackMessage feedback_msg;
    
    if (!ProtocolParser::decodeFeedbackMessage(can_msg.data, feedback_msg)) {
        last_error_ = CANError::INVALID_PARAMETER;
        error_count_++;
        LOG_ERROR("FeedbackProcessor: Message decode failed!");
        return;
    }
      
    // Update latest feedback data
    {
        std::lock_guard<std::mutex> lock(feedback_mutex_);
        latest_feedback_ = feedback_msg;
        feedback_valid_ = true;
        last_receive_time_ = std::chrono::system_clock::now();
    }
    
    receive_count_++;
    last_error_ = CANError::SUCCESS;
    
    LOG_INFO_THROTTLE(2.0, "FeedbackProcessor: Message decoded #%lu, READY=%d, SOC=%d%%, Voltage=%d, Current=%d", 
                      receive_count_.load(), 
                      feedback_msg.remote_feedback_READY,
                      feedback_msg.remote_feedback_SOC,
                      feedback_msg.remote_feedback_Voltage,
                      feedback_msg.remote_feedback_Current);
        
    // Call callback function (must be done outside the lock to avoid deadlock!)
    FeedbackCallback callback_copy;
    {
        std::lock_guard<std::mutex> lock(feedback_mutex_);
        callback_copy = feedback_callback_;
    }
    
    if (callback_copy) {
        LOG_INFO_ONCE("FeedbackProcessor: Calling callback function");
        callback_copy(feedback_msg);
    } else {
        LOG_WARN_ONCE("FeedbackProcessor: Callback function NOT set!");
    }
}



} // namespace TrackedVehicleCAN
