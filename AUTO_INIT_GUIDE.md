# 自动初始化功能使用指南

## 功能说明

现在系统支持**自动初始化功能**！启动节点后，系统会自动发送初始化命令，再也不用在大冷天手敲pub指令了！🎉

## 自动初始化内容

默认情况下，启动3秒后会自动执行以下初始化序列：

1. **远程控制使能** - 启用远程控制
2. **设置UWB模式** - 将车辆模式设置为UWB
3. **挂D档** - 将档位设置为前进档

## 快速使用

### 方法1：使用默认配置（推荐）

直接启动launch文件即可，默认已启用自动初始化：

```bash
roslaunch can_test tracked_vehicle.launch
```

启动日志会显示：
```
Auto initialization enabled, will execute in 3.0 seconds...
========================================
Auto initialization sequence starting...
========================================
[Auto Init] Step 1/3: Sending remote control enable...
[Auto Init] Step 2/3: Setting mode to UWB...
[Auto Init] Step 3/3: Setting gear to D (Drive/Forward)...
========================================
Auto initialization completed successfully!
Vehicle is ready to go!
========================================
```

### 方法2：自定义配置

你可以通过launch参数自定义自动初始化行为：

```bash
roslaunch can_test tracked_vehicle.launch \
    auto_init_enable:=true \
    auto_init_delay:=5.0 \
    auto_init_mode:=0 \
    auto_init_gear:=1
```

### 方法3：禁用自动初始化

如果你想手动控制初始化过程：

```bash
roslaunch can_test tracked_vehicle.launch auto_init_enable:=false
```

然后手动发送命令：
```bash
# 启用远程控制
rostopic pub /tracked_vehicle/remote_enable std_msgs/Bool "data: true"

# 设置UWB模式
rostopic pub /tracked_vehicle/mode std_msgs/UInt8 "data: 1"

# 挂D档
rostopic pub /tracked_vehicle/gear std_msgs/UInt8 "data: 1"
```

## 参数说明

| 参数名称 | 类型 | 默认值 | 说明 |
|---------|------|--------|------|
| `auto_init_enable` | bool | true | 是否启用自动初始化 |
| `auto_init_delay` | double | 3.0 | 启动后延迟几秒执行（建议2-5秒） |
| `auto_init_remote_enable` | bool | true | 是否发送远程控制使能 |
| `auto_init_mode` | int | 1 | 模式：0=Normal, 1=UWB, 2=Auto |
| `auto_init_gear` | int | 1 | 档位：0=P, 1=D, 2=N, 3=R |

## 常见场景配置

### 场景1：标准启动（默认）
适用于大多数情况：远程控制 + UWB模式 + D档
```bash
roslaunch can_test tracked_vehicle.launch
```

### 场景2：Normal模式启动
使用普通模式而非UWB：
```bash
roslaunch can_test tracked_vehicle.launch auto_init_mode:=0
```

### 场景3：只使能不换档
只发送远程控制使能和模式，不自动换档（保持P档）：
```bash
roslaunch can_test tracked_vehicle.launch auto_init_gear:=0
```

### 场景4：延迟启动
如果CAN通信需要更长的稳定时间，增加延迟：
```bash
roslaunch can_test tracked_vehicle.launch auto_init_delay:=5.0
```

## 注意事项

1. **安全第一**：确保车辆周围环境安全后再启动系统
2. **延迟时间**：建议延迟时间设置为2-5秒，确保CAN通信稳定
3. **手动覆盖**：自动初始化后，你仍然可以通过topic手动修改模式和档位
4. **紧急停止**：任何时候都可以通过紧急停止按钮或发送急停命令来停止车辆

## 故障排查

### 问题1：自动初始化没有执行
**解决方案**：
- 检查 `auto_init_enable` 是否设置为 `true`
- 查看终端日志，确认节点是否正常启动

### 问题2：初始化后车辆没有响应
**解决方案**：
- 检查CAN连接是否正常
- 确认车辆反馈消息是否正常接收（查看 `/vehicle_feedback` topic）
- 检查车辆硬件状态（电源、急停按钮等）

### 问题3：想要修改默认配置
**解决方案**：
直接编辑launch文件 `tracked_vehicle.launch`，修改对应参数的 `default` 值

## 技术实现

自动初始化功能通过ROS定时器实现，在节点启动后延迟指定时间执行。实现细节：
- 使用oneshot定时器，确保只执行一次
- 每个命令之间有300ms延迟，确保CAN通信可靠
- 参数化设计，灵活配置

---

**享受更便捷的启动体验吧！** 😊

