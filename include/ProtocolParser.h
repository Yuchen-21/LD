#ifndef PROTOCOL_PARSER_H
#define PROTOCOL_PARSER_H

#include "DataStructures.h"
#include <cstdint>

namespace TrackedVehicleCAN {

/**
 * 协议解析器类
 * 负责CAN消息的编码和解码
 */
class ProtocolParser {
public:
    ProtocolParser();
    ~ProtocolParser();
    
    /**
     * 将远程控制消息编码为CAN数据
     * @param control_msg 控制消息结构体
     * @param can_data 输出的CAN数据数组(8字节)
     * @return 成功返回true，失败返回false
     */
    static bool encodeControlMessage(const RemoteControlMessage& control_msg, uint8_t* can_data);
    
    /**
     * 将CAN数据解码为反馈消息
     * @param can_data CAN数据数组(8字节)
     * @param feedback_msg 输出的反馈消息结构体
     * @return 成功返回true，失败返回false
     */
    static bool decodeFeedbackMessage(const uint8_t* can_data, RemoteFeedbackMessage& feedback_msg);
    
    
private:
    /**
     * 字节序转换辅助函数
     */
    static uint16_t hostToLittleEndian16(uint16_t value);
    static uint16_t littleEndianToHost16(uint16_t value);
    static int16_t hostToLittleEndianS16(int16_t value);
    static int16_t littleEndianToHostS16(int16_t value);
};

} // namespace TrackedVehicleCAN

#endif // PROTOCOL_PARSER_H