#include "ProtocolParser.h"
#include "SystemConfig.h"
#include <cstring>
#include <algorithm>

namespace TrackedVehicleCAN {

static uint8_t remote_rolling = 0;
bool ProtocolParser::encodeControlMessage(const RemoteControlMessage& msg, uint8_t* data) {
    if (!data) {
        return false;
    }
    
    // 清零数据缓冲区
    std::memset(data, 0, 8);
    
    // 按照更新后的协议位域进行编码
    // data[0]: 组合所有单bit字段
    // Bit 0: remote_enable
    // Bit 1: remote_emerSTOP
    // Bits 2-3: remote_gear
    // Bits 4-5: remote_mode
    // Bit 6: remote_self_rotation
    // Bit 7: remote_self_destory
    data[0] = (msg.remote_enable & 0x01) |
              ((msg.remote_emerSTOP & 0x01) << 1) |
              ((msg.remote_gear & 0x03) << 2) |
              ((msg.remote_mode & 0x03) << 4) |
              ((msg.remote_self_rotation & 0x01) << 6) |
              ((msg.remote_self_destory & 0x01) << 7);
    
    // data[1]-data[2]: remote_spd_ctrl (startbit=8, length=16, Intel字节序)
    uint16_t speed = hostToLittleEndian16(msg.remote_spd_ctrl);
    std::memcpy(&data[1], &speed, 2);
    
    // data[3]-data[4]: remote_steer_ctrl (startbit=24, length=16, Intel字节序)
    uint16_t steer = hostToLittleEndian16(msg.remote_steer_ctrl);
    std::memcpy(&data[3], &steer, 2);
    
    // data[5]: remote_brk_ctrl (startbit=40, length=8)
    data[5] = msg.remote_brk_ctrl;

    // data[6]: bit 48 APU使能 + bit 49-55 保留
    data[6] = (msg.remote_apu_enable & 0x01) | ((msg.reserved & 0x7F) << 1);
    
    remote_rolling++;
    // data[7]: remote_rolling (startbit=56, length=8)
    // Bit 7 of data[7] (bit 63 in the 64-bit frame)
    data[7] = remote_rolling;
    
    return true;
}

bool ProtocolParser::decodeFeedbackMessage(const uint8_t* data, RemoteFeedbackMessage& msg) {
    if (!data) {
        return false;
    }
    
    // 清零消息结构
    std::memset(&msg, 0, sizeof(msg));
    
    // 按照更新后的协议位域进行解码
    // READY: bit 0
    msg.remote_feedback_READY = (data[0] & 0x01);
    // reserved1: bits 1-3
    msg.reserved1 = (data[0] >> 1) & 0x07;
    
    // Remote_feedback_Current: startbit=4, length=10 (bit 4-13)
    // bit 4-7 在 data[0], bit 8-13 在 data[1]
    uint16_t current = ((data[0] >> 4) & 0x0F) |  // data[0]的bit 4-7作为低4位
                      (((uint16_t)(data[1] & 0x3F)) << 4);  // data[1]的bit 0-5作为高6位
    msg.remote_feedback_Current = current;
    
    // Remote_feedback_Voltage: startbit=14, length=10 (bit 14-23)
    // bit 14-15 在 data[1], bit 16-23 在 data[2]
    uint16_t voltage = ((data[1] >> 6) & 0x03) |  // data[1]的bit 6-7作为低2位
                      (((uint16_t)data[2]) << 2);  // data[2]的bit 0-7作为高8位
    msg.remote_feedback_Voltage = voltage;
    
    // Remote_feedback_SOC: startbit=24, length=8 (bit 24-31)
    msg.remote_feedback_SOC = data[3];
    
    // 线速度: startbit=32, length=10 → data[4] (8bit) + data[5]低2bit
    uint16_t spd_v = (uint16_t)data[4] | (((uint16_t)(data[5] & 0x03)) << 8);
    msg.remote_feedback_spd_V = spd_v;
    // 角速度: startbit=42, length=10 → data[5]高6bit + data[6]低4bit
    uint16_t ang_v = ((uint16_t)((data[5] >> 2) & 0x3F)) | (((uint16_t)(data[6] & 0x0F)) << 6);
    msg.remote_feedback_Ang_V = ang_v;
    
    // 故障等级: startbit=52, length=4 → data[6]高4bit
    msg.remote_feedback_FaultLevel = (data[6] >> 4) & 0x0F;
    
    // Remote_feedback_FaultCode: startbit=56, length=8 (bit 56-63)
    msg.remote_feedback_FaultCode = data[7];
    
    return true;
}

uint16_t ProtocolParser::hostToLittleEndian16(uint16_t host_16bits) {
    return host_16bits;
}

uint16_t ProtocolParser::littleEndianToHost16(uint16_t little_endian_16bits) {
    return little_endian_16bits;
}

int16_t ProtocolParser::hostToLittleEndianS16(int16_t host_16bits) {
    return host_16bits;
}

int16_t ProtocolParser::littleEndianToHostS16(int16_t little_endian_16bits) {
    return little_endian_16bits;
}

} // namespace TrackedVehicleCAN
