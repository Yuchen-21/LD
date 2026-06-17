# 履带车CAN控制系统

基于Linux SocketCAN的履带车远程控制系统，使用C++11标准开发。

## 项目概述

本项目实现了一个完整的履带车CAN总线控制系统，支持远程控制指令发送和车辆状态反馈接收。系统采用模块化设计，包含以下核心组件：

- **CANInterface**: CAN总线通信接口
- **ControlManager**: 控制指令管理器
- **FeedbackProcessor**: 反馈数据处理器
- **ProtocolParser**: 协议解析器

## 功能特性

### 控制功能
- 远程使能控制
- 紧急停止
- 速度控制 (m/s)
- 转向控制 (rad/s)
- 制动控制 (0-100%)
- 档位控制 (前进/后退/空档)
- 驾驶模式 (手动/自动)
- 自转功能
- 电子驻车制动

### 反馈功能
- 车辆就绪状态
- 电流监测
- 电压监测
- 电池SOC (0-100%)
- 线速度 (m/s)
- 角速度 (rad/s)
- 故障信息和等级

## 系统要求

- Linux操作系统
- C++11编译器 (GCC 4.8+)
- CMake 3.10+
- Linux SocketCAN支持
- 可访问的CAN接口设备

## 编译安装

### 1. 克隆项目
```bash
git clone <repository_url>
cd can_test
```

### 2. 创建构建目录
```bash
mkdir build
cd build
```

### 3. 配置和编译
```bash
cmake ..
make
```

### 4. 安装 (可选)
```bash
sudo make install
```

## 使用方法

### 1. 配置CAN接口

首先需要配置CAN接口，例如设置can0：

```bash
# 设置CAN接口波特率为500kbps
sudo ip link set can0 type can bitrate 500000

# 启动CAN接口
sudo ip link set up can0

# 检查CAN接口状态
ip link show can0
```

### 2. 运行主程序

```bash
# 运行主演示程序
./TrackedVehicleCANDemo

```

### 3. 编程接口使用

```cpp
#include "CANInterface.h"
#include "ControlManager.h"
#include "FeedbackProcessor.h"
#include "SystemConfig.h"

using namespace TrackedVehicleCAN;

int main() {
    // 创建配置
    SystemConfig config;
    config.can_interface_name = "can0";
    config.control_can_id = 0x123;
    config.feedback_can_id = 0x456;
    
    // 创建CAN接口
    auto can_interface = std::make_shared<CANInterface>();
    can_interface->initialize(config.can_interface_name);
    
    // 创建控制管理器
    auto control_manager = std::make_shared<ControlManager>(can_interface);
    control_manager->initialize(config);
    control_manager->start();
    
    // 发送控制命令
    control_manager->sendRemoteEnable(true);
    control_manager->sendSpeedControl(1.0); // 1.0 m/s
    control_manager->sendSteerControl(-1.0); // 左转
    
    // 创建反馈处理器
    auto feedback_processor = std::make_shared<FeedbackProcessor>(can_interface);
    feedback_processor->initialize(config);
    feedback_processor->start();
    
    // 检查反馈数据
    if (feedback_processor->isFeedbackValid()) {
        auto feedback = feedback_processor->getLatestFeedback();
        std::cout << "车辆就绪: " << feedback.ready_status << std::endl;
        std::cout << "当前速度: " << feedback.left_track_spd << std::endl;
    }
    
    return 0;
}
```

## CAN协议说明

### 控制消息格式 (8字节)

| 字节 | 位 | 字段 | 类型 | 说明 |
|------|----|----- |------|------|
| 0 | 0 | remote_enable | uint8_t | 远程使能 (0/1) |
| 1 | 0 | remote_emerSTOP | uint8_t | 紧急停止 (0/1) |
| 2-3 | - | remote_spd_ctrl | uint16_t | 速度控制 (0-2000 mm/s) |
| 4-5 | - | remote_steer_ctrl | int16_t | 转向控制 (-1000~+1000) |
| 6 | - | remote_brk_ctrl | uint8_t | 制动控制 (0-100%) |
| 7 | 0-1 | remote_gear | uint8_t | 档位 (0:空档, 1:前进, 2:后退) |
| 7 | 2-3 | remote_mode | uint8_t | 模式 (0:手动, 1:自动) |
| 7 | 4 | remote_self_rotation | uint8_t | 自转使能 (0/1) |
| 7 | 5 | remote_EPB_en | uint8_t | 电子驻车 (0/1) |

### 反馈消息格式 (8字节)

| 字节 | 位 | 字段 | 类型 | 说明 |
|------|----|----- |------|------|
| 0 | 0 | ready_status | uint8_t | 就绪状态 (0/1) |
| 1-2 | - | current_value | uint16_t | 电流值 (0-1000 A) |
| 3 | - | voltage_value | uint8_t | 电压值 (×10, 0-1000 V) |
| 4 | - | soc_value | uint8_t | SOC值 (0-100%) |
| 5 | - | left_track_spd | int8_t | 左履带速度 (×10, -1000~+1000 mm/s) |
| 6 | - | right_track_spd | int8_t | 右履带速度 (×10, -1000~+1000 mm/s) |
| 7 | 0-3 | fault_info | uint8_t | 故障信息 |
| 7 | 4-7 | fault_level | uint8_t | 故障等级 (0:无故障, 1:警告, 2:错误, 3:严重) |

## 故障排除

### 1. CAN接口初始化失败
- 检查CAN接口是否存在: `ip link show`
- 检查CAN接口是否启动: `ip link set up can0`
- 检查权限: 确保有访问CAN设备的权限

### 2. 编译错误
- 检查C++11支持: `g++ --version`
- 检查CMake版本: `cmake --version`
- 检查Linux头文件: 确保安装了linux-headers

### 3. 运行时错误
- 检查CAN总线连接
- 检查CAN ID配置是否正确
- 使用`candump can0`监控CAN总线流量

## 开发说明

### 项目结构
```
can_test/
├── CMakeLists.txt          # CMake构建配置
├── README.md               # 项目说明文档
├── include/                # 头文件目录
│   ├── CANInterface.h      # CAN接口类
│   ├── ControlManager.h    # 控制管理器
│   ├── FeedbackProcessor.h # 反馈处理器
│   ├── ProtocolParser.h    # 协议解析器
│   ├── DataStructures.h    # 数据结构定义
│   └── SystemConfig.h      # 系统配置
├── src/                    # 源文件目录
│   ├── CANInterface.cpp
│   ├── ControlManager.cpp
│   ├── FeedbackProcessor.cpp
│   ├── ProtocolParser.cpp
│   └── main.cpp            # 主程序
└── examples/               # 示例程序
    └── simple_example.cpp
```

### 扩展开发
- 添加新的控制命令: 修改`RemoteControlMessage`结构和`ProtocolParser`
- 添加新的反馈数据: 修改`RemoteFeedbackMessage`结构和`ProtocolParser`
- 自定义CAN ID: 修改`SystemConfig`配置
- 添加新的通信接口: 继承`CANInterface`基类

## 许可证

本项目采用MIT许可证，详见LICENSE文件。

## 联系方式

如有问题或建议，请联系项目维护者。