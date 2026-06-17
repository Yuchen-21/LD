#include "CANInterface.h"
#include "ControlManager.h"
#include "FeedbackProcessor.h"
#include "ProtocolParser.h"
#include "SystemConfig.h"
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <signal.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <atomic>

using namespace TrackedVehicleCAN;

// 全局变量用于信号处理
static bool g_running = true;
static std::atomic<bool> g_feedback_flag(false); 
// 键盘输入相关函数
int kbhit() {
    struct termios oldt, newt;
    int ch;
    int oldf;
    
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    
    ch = getchar();
    
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    
    if(ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    
    return 0;
}

int getch() {
    struct termios oldt, newt;
    int ch;
    
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    
    ch = getchar();
    
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    
    return ch;
}

// 显示控制菜单
void showControlMenu() {
    std::cout << "\n=== 键盘控制菜单 ===" << std::endl;
    std::cout << "e - 启用远程控制" << std::endl;
    std::cout << "f - 禁用远程控制" << std::endl;
    std::cout << "x - 紧急停止" << std::endl;
    std::cout << "1 - 设置P档位" << std::endl;
    std::cout << "2 - 设置D档位" << std::endl;
    std::cout << "3 - 设置R档位" << std::endl;
    std::cout << "4 - 设置N档位" << std::endl;
    std::cout << "n - 设置普通模式" << std::endl;
    std::cout << "u - 设置UWB模式" << std::endl;
    std::cout << "t - 设置自动模式" << std::endl;
    std::cout << "w - 前进 (速度+10)" << std::endl;
    std::cout << "s - 后退 (速度-10)" << std::endl;
    std::cout << "a - 左转 (转向-5)" << std::endl;
    std::cout << "d - 右转 (转向+5)" << std::endl;
    std::cout << "空格 - 制动 (50% 制动力)" << std::endl;
    std::cout << "r - 释放制动" << std::endl;
    std::cout << "0 - 停止 (速度归零)" << std::endl;
    std::cout << "h - 显示此菜单" << std::endl;
    std::cout << "q - 退出程序" << std::endl;
    std::cout << "==================" << std::endl;
}

// 信号处理函数
void signalHandler(int signal) {
    std::cout << "\n接收到信号 " << signal << "，正在退出..." << std::endl;
    g_running = false;
}

// 反馈数据回调函数
void feedbackCallback(const RemoteFeedbackMessage& feedback) {
    // std::cout << "收到反馈数据:" << std::endl;
    g_feedback_flag = true;
}

int main(int argc, char* argv[]) {
    std::cout << "履带车CAN控制系统演示程序" << std::endl;
    std::cout << "============================" << std::endl;
    
    // 注册信号处理
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // 创建系统配置
    SystemConfig config;
    config.can_interface = "can0";
    config.control_can_id = 0x660;
    config.feedback_can_id = 0x680;
    config.send_interval_ms = 100;
    config.receive_timeout_ms = 1000;
    
    std::cout << "配置信息:" << std::endl;
    std::cout << "  CAN接口: " << config.can_interface << std::endl;
    std::cout << "  控制消息ID: 0x" << std::hex << config.control_can_id << std::dec << std::endl;
    std::cout << "  反馈消息ID: 0x" << std::hex << config.feedback_can_id << std::dec << std::endl;
    std::cout << "  发送间隔: " << config.send_interval_ms << " ms" << std::endl;
    std::cout << "  接收超时: " << config.receive_timeout_ms << " ms" << std::endl;
    std::cout << std::endl;
    
    // 创建CAN接口
    auto can_interface = std::make_shared<CANInterface>();
    
    // 初始化CAN接口
    std::cout << "初始化CAN接口..." << std::endl;
    if (!can_interface->initialize(config.can_interface)) {
        std::cerr << "错误: CAN接口初始化失败!" << std::endl;
        std::cerr << "请确保:" << std::endl;
        std::cerr << "  1. CAN接口 " << config.can_interface << " 存在" << std::endl;
        std::cerr << "  2. 具有足够的权限访问CAN接口" << std::endl;
        std::cerr << "  3. CAN接口已正确配置" << std::endl;
        return -1;
    }
    std::cout << "CAN接口初始化成功!" << std::endl;
    
    // 创建控制管理器
    auto control_manager = std::make_shared<ControlManager>(can_interface);
    if (!control_manager->initialize(config)) {
        std::cerr << "错误: 控制管理器初始化失败!" << std::endl;
        return -1;
    }
    std::cout << "控制管理器初始化成功!" << std::endl;
    
    // 创建反馈处理器
    auto feedback_processor = std::make_shared<FeedbackProcessor>(can_interface);
    if (!feedback_processor->initialize(config)) {
        std::cerr << "错误: 反馈处理器初始化失败!" << std::endl;
        return -1;
    }
    
    // 设置反馈回调
    feedback_processor->setFeedbackCallback(feedbackCallback);
    std::cout << "反馈处理器初始化成功!" << std::endl;
        
    // 启动服务
    std::cout << "\n启动服务..." << std::endl;
    
    if (!feedback_processor->start()) {
        std::cerr << "错误: 反馈处理器启动失败!" << std::endl;
        return -1;
    }
    std::cout << "反馈处理器启动成功!" << std::endl;
    
    // 创建控制消息发送线程
    std::thread control_send_thread([&]() {
        while (g_running) {
            control_manager->sendCurrentControlMessage();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });

    std::cout << "\n系统运行中... (按Ctrl+C退出)" << std::endl;
    std::cout << "============================" << std::endl;
    
    // 显示控制菜单
    showControlMenu();
    
    // 键盘控制循环
    // 当前速度设置（米/秒）
    static float current_speed = 0.0f;
    // 当前角速度设置（弧度/秒）
    static float current_steer = 0.0f;
    static int count = 0;
    // 初始发送0角速度
    control_manager->sendSteerControl(current_steer);
    while (g_running) {

        if(g_feedback_flag)
        {
            g_feedback_flag = false;
            if(feedback_processor->isFeedbackValid() && (count % 20 == 0))
            {
                std::cout << "READY:" << (int)feedback_processor->getReadyStatus() << std::endl; 
                std::cout << "CURRENT:" << feedback_processor->getCurrentFeedback() << std::endl;
                std::cout << "VOLTAGE:" << feedback_processor->getVoltageFeedback() << std::endl;
                std::cout << "SOC:" << (int)feedback_processor->getSOCFeedback() << std::endl;
                std::cout << "SPEED:" << feedback_processor->getSpeed() << std::endl;
                std::cout << "ANG_V:" << feedback_processor->getAngularVelocity() << std::endl;
                std::cout << "FAULT_LEVEL:" << (int)feedback_processor->getFaultLevel() << std::endl;
                std::cout << "FAULT_CODE:" << (int)feedback_processor->getFaultCode() << std::endl;
                std::cout << "---------------------------------------------------" << std::endl;
            }
            count++;     
        }

        // 检查键盘输入
        if (kbhit()) {
            char key = getch();
            
            switch (key) {
                case 'e':
                    std::cout << "\n执行: 启用远程控制" << std::endl;
                    control_manager->sendRemoteEnable(true);
                    break;
                    
                case 'f':
                     std::cout << "\n执行: 禁用远程控制" << std::endl;
                     control_manager->sendRemoteEnable(false);
                     break;
                    
                case 'x':
                    std::cout << "\n执行: 紧急停止" << std::endl;
                    control_manager->sendEmergencyStop();
                    current_speed = 0.0f;
                    current_steer = 0.0f;
                    break;

                case '1':
                    std::cout << "\n执行: 设置P档位" << std::endl;
                    control_manager->setGear(VehicleGear::PARK);
                    break;

                case '2':
                    std::cout << "\n执行: 设置前进档位" << std::endl;
                    control_manager->setGear(VehicleGear::FORWARD);
                    break;
                    
                case '3':
                    std::cout << "\n执行: 设置倒车档位" << std::endl;
                    control_manager->setGear(VehicleGear::REVERSE);
                    break;
                    
                case '4':
                    std::cout << "\n执行: 设置空档" << std::endl;
                    control_manager->setGear(VehicleGear::NEUTRAL);
                    break;
                    
                case 'n':
                    std::cout << "\n执行: 设置普通模式" << std::endl;
                    control_manager->setMode(VehicleMode::NORMAL);
                    break;
                case 'm':
                    std::cout << "\n执行: 设置静默模式" << std::endl;
                    control_manager->setMode(VehicleMode::SILENT);
                    break;
                case 'u':
                     std::cout << "\n执行: 设置UWB模式" << std::endl;
                     control_manager->setMode(VehicleMode::UWB);
                     break;
                     
                 case 't':
                     std::cout << "\n执行: 设置自动模式" << std::endl;
                     control_manager->setMode(VehicleMode::AUTO);
                     break;
                    
                case 'w':
                    current_speed += 0.1f;
                    if(current_speed > 5.0f) current_speed = 5.0f;
                    std::cout << "\n执行: 前进，当前速度: " << current_speed << " m/s" << std::endl;
                    control_manager->sendSpeedControl(current_speed);
                    break;
                    
                case 's':
                    current_speed -= 0.1f;
                    if(current_speed < 0.0f) current_speed = 0.0f;
                    std::cout << "\n执行: 后退，当前速度: " << current_speed << " m/s" << std::endl;
                    control_manager->sendSpeedControl(current_speed);
                    break;
                    
                case 'a':
                    current_steer -= 0.01f;
                    if (current_steer < -2.0f) current_steer = -2.0f;
                    std::cout << "\n执行: 左转，当前角速度: " << current_steer << " rad/s" << std::endl;
                    control_manager->sendSteerControl(current_steer);
                    break;
                    
                case 'd':
                    current_steer += 0.01f;
                    if (current_steer > 2.0f) current_steer = 2.0f;
                    std::cout << "\n执行: 右转，当前转向: " << current_steer << " rad/s" << std::endl;
                    control_manager->sendSteerControl(current_steer);
                    break;
                    
                case ' ':
                    std::cout << "\n执行: 应用制动 (50% 制动力)" << std::endl;
                    control_manager->sendBrakeControl(50);
                    break;
                    
                case 'r':
                    std::cout << "\n执行: 释放制动" << std::endl;
                    control_manager->sendBrakeControl(0);
                    break;
                    
                case '0':
                    current_speed = 0.0f;
                    current_steer = 0.0f;
                    std::cout << "\n执行: 停止 (速度和转向归零)" << std::endl;
                    control_manager->sendSpeedControl(current_speed);
                    control_manager->sendSteerControl(current_steer);
                    break;
                    
                case 'h':
                    showControlMenu();
                    break;
                    
                case 'q':
                    std::cout << "\n用户请求退出程序" << std::endl;
                    g_running = false;
                    break;
                    
                default:
                    // 忽略未知按键
                    break;
            }
        }
        
        // 短暂休眠
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    
    // 清理资源
    std::cout << "\n正在停止服务..." << std::endl;
    feedback_processor->stop();
    g_running = false;  // 通知发送线程退出
    if (control_send_thread.joinable()) {
        control_send_thread.join();  // 等待发送线程结束
    }
    can_interface->close();
    
    std::cout << "程序已退出" << std::endl;
    return 0;
}