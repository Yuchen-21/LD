# track_veh_adapter 说明

## 编译
```bash
cd /home/yyc_orin/extend/YYC/LD/LD_new_1230_v1/src/can_test
mkdir -p build
cd build

# 指向本仓库内的 zy_interface_lib
cmake .. -DZY_INTERFACE_ROOT=/home/yyc_orin/extend/YYC/LD/LD_new_1230_v1/src/zy_interface_lib
make -j
```

## 运行
```bash
# 如果有真实 CAN 设备
sudo ip link set can0 type can bitrate 500000
sudo ip link set up can0

./tracked_lcm_node
# 或指定接口名
./tracked_lcm_node can0
```

### 无 CAN 设备的验证模式（Dry-Run）
- 若 `can0` 不存在或初始化失败，节点不会退出，会打印：
  - `CAN interface not available: can0, running in dry-run mode`
- 在此模式下：
  - LCM 动作指令仍会被接收并立即回 `cmd_response_t`（`resp_code=1`）。
  - `result` 字段为 `RECEIVED_NO_CAN`。
  - 不会下发真实 CAN。

## LCM 功能映射
### 动作指令（REQ_TYPE_ACTION）
- `REQ_ACTION_MOVE_VEH`
  - `vel_linear[0]` -> `sendSpeedControl(vx)`
  - `vel_steer[2]` -> `sendSteerControl(yaw)`
  - 同时按速度符号记录档位（F/R/P），用于查询反馈。
- `REQ_ACTION_SHIFT_D/P/N/R`
  - 直接调用 `setGear(...)`，并更新档位记录。

### 查询指令（REQ_TYPE_QUERY）
- `REQ_QUERY_STATE_MC`
  - 速度/角速度/电池等来自反馈处理器
  - 档位状态采用“最近一次下发记录值”

## 响应策略
- 动作指令：收到后立即回复（ACK）
  - `resp_code=1`
  - `result=RECEIVED` 或 `RECEIVED_NO_CAN`
- 不支持的动作：
  - `resp_code=-1`
  - `result=UNSUPPORTED`
- CAN 下发失败：
  - `resp_code=-1`
  - `result=FAILED`

## 关键修改点
- LCM 逻辑入口：`can_test/src/tracked_lcm_node.cpp`
  - `lcmRequestThread()`：动作/查询处理逻辑
  - `buildLcmQueryResp()`：查询反馈填充
  - `buildLcmActionResp()`：动作响应构建
- CAN 下发逻辑：
  - `can_test/src/ControlManager.cpp`
  - `can_test/src/ProtocolParser.cpp`
  - `can_test/include/DataStructures.h`
- CAN 参数与限制：`can_test/include/SystemConfig.h`

## 备注
- 节点仅依赖 LCM，不需要 ROS。
- 档位反馈当前没有来自 CAN 的真实反馈，使用“最近一次下发值”。
