#include "bean/DeviceFactory.hpp"

#if 1
/*************************************************************************
 * BaseProxy 实现 - 封装命令请求
 *************************************************************************/
int32_t BaseProxy::encaseActionRequest(int32_t cmd, int32_t op, CBP::request_action_t& reqbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_ACTION);
    head.set_msgtype(UNI_REQUEST_MSG);
    head.set_dest(dest_index);
    head.set_source(self_index);

    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.req_body) {
        reqbody.set_cmdop(cmd, op);
        *static_cast<CBP::request_action_t*>(outmsg.req_body) = reqbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseProxy::encaseQueryRequest(int32_t cmd, int32_t op, CBP::request_query_t& reqbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_QUERY);
    head.set_msgtype(UNI_REQUEST_MSG);
    head.set_dest(dest_index);
    head.set_source(self_index);

    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.req_body) {
        reqbody.set_cmdop(cmd, op);
        *static_cast<CBP::request_query_t*>(outmsg.req_body) = reqbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseProxy::encaseAutoRequest(int32_t cmd, int32_t op, CBP::request_auto_t& reqbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_AUTO);
    head.set_msgtype(UNI_REQUEST_MSG);
    head.set_dest(dest_index);
    head.set_source(self_index);

    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.req_body) {
        reqbody.set_cmdop(cmd, op);
        *static_cast<CBP::request_auto_t*>(outmsg.req_body) = reqbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseProxy::encaseSpecRequest(int32_t cmd, int32_t op, CBP::request_spec_t& reqbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_SPEC);
    head.set_msgtype(UNI_REQUEST_MSG);
    head.set_dest(dest_index);
    head.set_source(self_index);

    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.req_body) {
        reqbody.set_cmdop(cmd, op);
        *static_cast<CBP::request_spec_t*>(outmsg.req_body) = reqbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseProxy::encaseConfigRequest(int32_t cmd, int32_t op, CBP::request_config_t& reqbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_CONFIG);
    head.set_msgtype(UNI_REQUEST_MSG);
    head.set_dest(dest_index);
    head.set_source(self_index);

    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.req_body) {
        reqbody.set_cmdop(cmd, op);
        *static_cast<CBP::request_config_t*>(outmsg.req_body) = reqbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseProxy::encaseTaskRequest(int32_t cmd, int32_t op, CBP::request_task_t& reqbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_TASK);
    head.set_msgtype(UNI_REQUEST_MSG);
    head.set_dest(dest_index);
    head.set_source(self_index);

    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.req_body) {
        reqbody.set_cmdop(cmd, op);
        *static_cast<CBP::request_task_t*>(outmsg.req_body) = reqbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

/*************************************************************************
 * BaseProxy 实现 - 解析命令响应
 *************************************************************************/
bool parseResponseInternal(const UniProtoMsg& inmsg, int32_t self_index_, int32_t dest_index_, \
    int32_t expected_cmd_type, int32_t& cmd, int32_t& op, int32_t& resp_code) 
{
    int32_t dev_type, dev_seq, dest, source, cmd_type, msg_type;
    std::string dev_name;
    const_cast<UniProtoMsg&>(inmsg).get_head(dev_type, dev_seq, dev_name, dest, source, cmd_type, msg_type);

    // 验证逻辑：
    // 1. 消息必须发给我 (dest == self_index_)
    // 2. 消息类型必须是响应
    // 3. 命令类型匹配
    
    if (dest != self_index_ || msg_type != UNI_RESPONSE_MSG || cmd_type != expected_cmd_type) {
        return false;
    }
    
    // 如果严格验证来源，可以检查 source == dest_index_
    // if (source != dest_index_) { ... }

    const_cast<UniProtoMsg&>(inmsg).get_cmdop(cmd, op);
    UniProtoMsgTail tail;
    const_cast<UniProtoMsg&>(inmsg).get_tail(tail);
    resp_code = tail.resp_code;
    return true;
}

int32_t BaseProxy::parseActionResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_action_t& respbody) {
    int32_t resp_code;
    if (parseResponseInternal(inmsg, self_index, dest_index, REQ_TYPE_ACTION, cmd, op, resp_code)) {
        if (inmsg.resp_body) {
            respbody = *static_cast<CBP::response_action_t*>(inmsg.resp_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseProxy::parseQueryResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_query_t& respbody) {
    int32_t resp_code;
    if (parseResponseInternal(inmsg, self_index, dest_index, REQ_TYPE_QUERY, cmd, op, resp_code)) {
        if (inmsg.resp_body) {
            respbody = *static_cast<CBP::response_query_t*>(inmsg.resp_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseProxy::parseAutoResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_auto_t& respbody) {
    int32_t resp_code;
    if (parseResponseInternal(inmsg, self_index, dest_index, REQ_TYPE_AUTO, cmd, op, resp_code)) {
        if (inmsg.resp_body) {
            respbody = *static_cast<CBP::response_auto_t*>(inmsg.resp_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseProxy::parseSpecResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_spec_t& respbody) {
    int32_t resp_code;
    if (parseResponseInternal(inmsg, self_index, dest_index, REQ_TYPE_SPEC, cmd, op, resp_code)) {
        if (inmsg.resp_body) {
            respbody = *static_cast<CBP::response_spec_t*>(inmsg.resp_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseProxy::parseConfigResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_config_t& respbody) {
    int32_t resp_code;
    if (parseResponseInternal(inmsg, self_index, dest_index, REQ_TYPE_CONFIG, cmd, op, resp_code)) {
        if (inmsg.resp_body) {
            respbody = *static_cast<CBP::response_config_t*>(inmsg.resp_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseProxy::parseTaskResponse(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::response_task_t& respbody) {
    int32_t resp_code;
    if (parseResponseInternal(inmsg, self_index, dest_index, REQ_TYPE_TASK, cmd, op, resp_code)) {
        if (inmsg.resp_body) {
            respbody = *static_cast<CBP::response_task_t*>(inmsg.resp_body);
            return 0;
        }
    }
    return -1;
}

/*************************************************************************
 * BaseProxy 实现 - 解析实时响应
 *************************************************************************/
bool parseRtpfInternal(const UniProtoMsg& inmsg, int32_t self_index_, int32_t dest_index_, int32_t expected_info_type, CBP::rtpf_response_t& respbody) {
    int32_t dev_type, dev_seq, dest, source, info_type, which_info, msg_type;
    std::string dev_name;
    const_cast<UniProtoMsg&>(inmsg).get_head(dev_type, dev_seq, dev_name, dest, source, info_type, which_info, msg_type);

    // 验证 dest == self_index_
    if (dest != self_index_ || msg_type != UNI_RTPFRESPONSE_MSG || info_type != expected_info_type) {
        return false;
    }

    if (inmsg.rtpf_body) {
        respbody = *static_cast<CBP::rtpf_response_t*>(inmsg.rtpf_body);
        return true;
    }
    return false;
}

int32_t BaseProxy::parseHeartbeatRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& respbody) {
    if (parseRtpfInternal(inmsg, self_index, dest_index, RTPF_TYPE_HEARTBEAT, respbody)) {
        return 0;
    }
    return -1;
}

int32_t BaseProxy::parseSysinfoRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& respbody) {
    if (parseRtpfInternal(inmsg, self_index, dest_index, RTPF_TYPE_SYSINFO, respbody)) {
        return 0;
    }
    return -1;
}

int32_t BaseProxy::parseTargetRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& respbody) {
    if (parseRtpfInternal(inmsg, self_index, dest_index, RTPF_TYPE_TARGET, respbody)) {
        return 0;
    }
    return -1;
}

int32_t BaseProxy::parseLocationRtpf(const UniProtoMsg& inmsg, CBP::rtpf_response_t& respbody) {
    if (parseRtpfInternal(inmsg, self_index, dest_index, RTPF_TYPE_LOCATION, respbody)) {
        return 0;
    }
    return -1;
}

/*************************************************************************
 * BaseEntity 实现 - 辅助功能
 *************************************************************************/
void BaseEntity::setResult(int32_t resp_code, std::string result) {
    curframe_tail.set_resp_code(resp_code);
    curframe_tail.set_result(result);
    // 自动填充时间戳和版本号
    curframe_tail.set_proto_ver(PROTOVER_MAJOR << 16 | PROTOVER_MINOR << 8 | PROTOVER_PATCH);
    curframe_tail.set_timestamp(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}

/*************************************************************************
 * BaseEntity 实现 - 解析请求
 *************************************************************************/
bool parseRequestInternal(const UniProtoMsg& inmsg, int32_t self_index_, int32_t expected_cmd_type, int32_t& source, int32_t& cmd, int32_t& op) {
    int32_t dev_type, dev_seq, dest, cmd_type, msg_type;
    std::string dev_name;
    const_cast<UniProtoMsg&>(inmsg).get_head(dev_type, dev_seq, dev_name, dest, source, cmd_type, msg_type);

    // 验证 dest 是否是本机 (self_index_)
    if (dest != self_index_ || msg_type != UNI_REQUEST_MSG || cmd_type != expected_cmd_type) {
        return false;
    }

    const_cast<UniProtoMsg&>(inmsg).get_cmdop(cmd, op);
    return true;
}

int32_t BaseEntity::parseActionRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_action_t& reqbody) {
    int32_t source;
    if (parseRequestInternal(inmsg, self_index, REQ_TYPE_ACTION, source, cmd, op)) {
        curframe_src = source;
        curframe_dest = self_index;
        if (inmsg.req_body) {
            reqbody = *static_cast<CBP::request_action_t*>(inmsg.req_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseEntity::parseQueryRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_query_t& reqbody) {
    int32_t source;
    if (parseRequestInternal(inmsg, self_index, REQ_TYPE_QUERY, source, cmd, op)) {
        curframe_src = source;
        curframe_dest = self_index;
        if (inmsg.req_body) {
            reqbody = *static_cast<CBP::request_query_t*>(inmsg.req_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseEntity::parseAutoRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_auto_t& reqbody) {
    int32_t source;
    if (parseRequestInternal(inmsg, self_index, REQ_TYPE_AUTO, source, cmd, op)) {
        curframe_src = source;
        curframe_dest = self_index;
        if (inmsg.req_body) {
            reqbody = *static_cast<CBP::request_auto_t*>(inmsg.req_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseEntity::parseSpecRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_spec_t& reqbody) {
    int32_t source;
    if (parseRequestInternal(inmsg, self_index, REQ_TYPE_SPEC, source, cmd, op)) {
        curframe_src = source;
        curframe_dest = self_index;
        if (inmsg.req_body) {
            reqbody = *static_cast<CBP::request_spec_t*>(inmsg.req_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseEntity::parseConfigRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_config_t& reqbody) {
    int32_t source;
    if (parseRequestInternal(inmsg, self_index, REQ_TYPE_CONFIG, source, cmd, op)) {
        curframe_src = source;
        curframe_dest = self_index;
        if (inmsg.req_body) {
            reqbody = *static_cast<CBP::request_config_t*>(inmsg.req_body);
            return 0;
        }
    }
    return -1;
}

int32_t BaseEntity::parseTaskRequest(const UniProtoMsg& inmsg, int32_t& cmd, int32_t& op, CBP::request_task_t& reqbody) {
    int32_t source;
    if (parseRequestInternal(inmsg, self_index, REQ_TYPE_TASK, source, cmd, op)) {
        curframe_src = source;
        curframe_dest = self_index;
        if (inmsg.req_body) {
            reqbody = *static_cast<CBP::request_task_t*>(inmsg.req_body);
            return 0;
        }
    }
    return -1;
}

/*************************************************************************
 * BaseEntity 实现 - 封装命令响应
 *************************************************************************/
int32_t BaseEntity::encaseActionResponse(int32_t cmd, int32_t op, CBP::response_action_t& respbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_ACTION);
    head.set_msgtype(UNI_RESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    tail = curframe_tail; // 使用保存的尾部状态 (含 resp_code)
    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.resp_body) {
        respbody.set_cmdop(cmd, op);
        *static_cast<CBP::response_action_t*>(outmsg.resp_body) = respbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseQueryResponse(int32_t cmd, int32_t op, CBP::response_query_t& respbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_QUERY);
    head.set_msgtype(UNI_RESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    tail = curframe_tail;
    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.resp_body) {
        respbody.set_cmdop(cmd, op);
        *static_cast<CBP::response_query_t*>(outmsg.resp_body) = respbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseAutoResponse(int32_t cmd, int32_t op, CBP::response_auto_t& respbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_AUTO);
    head.set_msgtype(UNI_RESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    tail = curframe_tail;
    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.resp_body) {
        respbody.set_cmdop(cmd, op);
        *static_cast<CBP::response_auto_t*>(outmsg.resp_body) = respbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseSpecResponse(int32_t cmd, int32_t op, CBP::response_spec_t& respbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_SPEC);
    head.set_msgtype(UNI_RESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    tail = curframe_tail;
    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.resp_body) {
        respbody.set_cmdop(cmd, op);
        *static_cast<CBP::response_spec_t*>(outmsg.resp_body) = respbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseConfigResponse(int32_t cmd, int32_t op, CBP::response_config_t& respbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_CONFIG);
    head.set_msgtype(UNI_RESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    tail = curframe_tail;
    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.resp_body) {
        respbody.set_cmdop(cmd, op);
        *static_cast<CBP::response_config_t*>(outmsg.resp_body) = respbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseTaskResponse(int32_t cmd, int32_t op, CBP::response_task_t& respbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_cmdtype(REQ_TYPE_TASK);
    head.set_msgtype(UNI_RESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    tail = curframe_tail;
    outmsg.init(head, tail);
    outmsg.create_cmdop(cmd, op);
    if (outmsg.resp_body) {
        respbody.set_cmdop(cmd, op);
        *static_cast<CBP::response_task_t*>(outmsg.resp_body) = respbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseHeartbeatRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_msgtype(UNI_RTPFRESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    outmsg.init(head, tail);
    outmsg.set_cmdop(RTPF_TYPE_HEARTBEAT, 0);
    if (outmsg.rtpf_body) {
        *static_cast<CBP::rtpf_response_t*>(outmsg.rtpf_body) = rtpfbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseSysinfoRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_msgtype(UNI_RTPFRESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    outmsg.init(head, tail);
    outmsg.set_cmdop(RTPF_TYPE_SYSINFO, 0);
    if (outmsg.rtpf_body) {
        *static_cast<CBP::rtpf_response_t*>(outmsg.rtpf_body) = rtpfbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseTargetRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_msgtype(UNI_RTPFRESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    outmsg.init(head, tail);
    outmsg.set_cmdop(RTPF_TYPE_TARGET, 0);
    if (outmsg.rtpf_body) {
        *static_cast<CBP::rtpf_response_t*>(outmsg.rtpf_body) = rtpfbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

int32_t BaseEntity::encaseLocationRtpf(const CBP::rtpf_response_t& rtpfbody, UniProtoMsg& outmsg) {
    UniProtoMsgHead head;
    UniProtoMsgTail tail;
    head.set_msgtype(UNI_RTPFRESPONSE_MSG);
    head.set_dest(curframe_src);
    head.set_source(self_index);
    
    outmsg.init(head, tail);
    outmsg.set_cmdop(RTPF_TYPE_LOCATION, 0);
    if (outmsg.rtpf_body) {
        *static_cast<CBP::rtpf_response_t*>(outmsg.rtpf_body) = rtpfbody;
        outmsg.encase_ok(true);
        return 0;
    } else {
        outmsg.encase_ok(false);
        return -1;
    }
}

/*************************************************************************
 * 具体设备类和工厂类实现
 *************************************************************************/
int32_t MotionControlProxy::move(float vx, float vy, float wz)
{
    int32_t ret = 0;
    int32_t cmd = REQ_ACTION_MOVE;
    CBP::request_action_t params;
    UniProtoMsg outmsg;
    float linear_x = vx;
    float linear_y = vy;
    float linear_z = 0.0f;
    float velsteer_r = 0.0f;
    float velsteer_p = 0.0f;
    float velsteer_y = wz;
    switch (chassis_kind) {
        case MotionChassisKind::Quadruped:
        case MotionChassisKind::Humanoid:
            cmd = REQ_ACTION_MOVE;
            break;
        case MotionChassisKind::Diff:
        case MotionChassisKind::Ackermann:
            cmd = REQ_ACTION_MOVE_VEH;
            linear_y = 0.0f;
            break;
    }
    params.set_vellinear(linear_x, linear_y, linear_z);
    params.set_velsteer(velsteer_r, velsteer_p, velsteer_y);
    ret = proxy->encaseActionRequest(cmd, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::start(void)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseActionRequest(REQ_ACTION_START, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::stop(void)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseActionRequest(REQ_ACTION_STOP, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}
int32_t MotionControlProxy::emergencyStop(void)
{
    int32_t ret = 0;
    CBP::request_spec_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseSpecRequest(REQ_SPEC_ENTER_EMGY_MC, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::setGear(VehicleGearMode gear)
{
    int32_t ret = 0;
    int32_t cmd = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;

    switch (gear) {
        case VehicleGearMode::NEUTRAL:
        case VehicleGearMode::FORWARD:
        case VehicleGearMode::PARK:
        case VehicleGearMode::REVERSE:
            cmd = static_cast<int32_t>(gear);
            break;
        default:
            ret = OSAL_INVALID_ARGS;
            OSAL_IS_NEGTIVE_RETURN(ret);
    }

    ret = proxy->encaseActionRequest(cmd, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}
// 开启/关闭远程控制，开了后可以用算法和遥控器来控制履带车
int32_t MotionControlProxy::enableRemoteControl(int32_t remote_flag_){
    int32_t ret = 0;
    int32_t cmd = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;

    switch (remote_flag_) {
        // 正常开关量，1为开启，2为关闭
        case 1:
        case 2:
            cmd = REQ_ACTION_MODE_SET;
            break;
        default:
            ret = OSAL_INVALID_ARGS;
            OSAL_IS_NEGTIVE_RETURN(ret);
    }
    params.veh_args.set_vehargs(0, remote_flag_);
    ret = proxy->encaseActionRequest(cmd, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::standUp(void)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseActionRequest(REQ_ACTION_STANDUP, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::sitDown(void)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseActionRequest(REQ_ACTION_SITDOWN, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::setCtrlMode(int32_t vehicle_mode, int32_t enable_flag){
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;

    switch (vehicle_mode) {
        case static_cast<int32_t>(VehicleMode::NORMAL):
        case static_cast<int32_t>(VehicleMode::UWB):
        case static_cast<int32_t>(VehicleMode::AUTO):
        case static_cast<int32_t>(VehicleMode::SILENT):
            break;
        default:
            ret = OSAL_INVALID_ARGS;
            OSAL_IS_NEGTIVE_RETURN(ret);
    }
    // 1开启，2关闭
    switch (enable_flag) {
        case 1:
        case 2:
            break;
        default:
            ret = OSAL_INVALID_ARGS;
            OSAL_IS_NEGTIVE_RETURN(ret);
    }

    params.veh_args.set_vehargs(vehicle_mode, enable_flag);
    ret = proxy->encaseActionRequest(REQ_ACTION_MODE_SET, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::setCtrlMode(int32_t mode)
{
    int32_t ret = 0;
    int32_t cmd = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    
    int32_t api_ver = 0;

    switch (chassis_kind) {
        case MotionChassisKind::QUADRUPED:
            if (mode == static_cast<int32_t>(MotionCtrlMode::LEGGED) || mode == static_cast<int32_t>(MotionCtrlMode::WHEELED) ||
                mode == static_cast<int32_t>(MotionCtrlMode::WHEELED_HIGH) || mode == static_cast<int32_t>(MotionCtrlMode::AUTOGAIT) ||
                mode == static_cast<int32_t>(MotionCtrlMode::WHEEL_LEGGED))
            cmd = mode;
            api_flag =1;
            break;
        case MotionChassisKind::HUMANOID:
            if (mode == static_cast<int32_t>(MotionCtrlMode::WALKGMP) || mode == static_cast<int32_t>(MotionCtrlMode::TURNGMP)) 
            cmd = mode;
            break;
        case MotionChassisKind::DIFF:
            if (mode == static_cast<int32_t>(VehicleMode::NORMAL) ||
                mode == static_cast<int32_t>(VehicleMode::UWB) ||
                mode == static_cast<int32_t>(VehicleMode::SILENT) ||
                mode == static_cast<int32_t>(VehicleMode::AUTO)) {
                // cmd = mode;
                api_flag =2;
            } 

        default:
            break;
    }

    if (api_ver = 1) {
        ret = proxy->encaseActionRequest(cmd, 0, params, outmsg);
        OSAL_IS_NEGTIVE_RETURN(ret);
        ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
        OSAL_IS_NEGTIVE_RETURN(ret);
    } else if (api_ver = 2) {
        params.veh_args.set_vehargs(mode, 0);
        ret = proxy->encaseActionRequest(REQ_ACTION_MODE_SET, 0, params, outmsg);
        OSAL_IS_NEGTIVE_RETURN(ret);
        ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
        OSAL_IS_NEGTIVE_RETURN(ret);   
    }
    return ret;
}

int32_t MotionControlProxy::jump(void)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseActionRequest(REQ_ACTION_JUMP, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::poseAdjust(action_pose_mc_t pose)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    params.set_mcpose(pose);
    ret = proxy->encaseActionRequest(REQ_ACTION_POSE_ADJUST, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}

int32_t MotionControlProxy::standed(void)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    

    ret = proxy->encaseActionRequest(REQ_ACTION_HOLDSTANDED, 0, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);
    return ret;
}



/**
 * @brief 人形上肢动作控制
 *
 * @param arm_type 手臂选择：1=左臂，2=右臂，3=双臂
 * @param action_name 动作名称（不区分大小写）
 *   - "swingarm"  → REQ_ACTION_UPLIMB_SWINGARM（连续摆臂）
 *   - "wave"      → REQ_ACTION_UPLIMB_WAVE（摆臂+挥手）
 *   - "handshake" → REQ_ACTION_UPLIMB_HANDSHAKE（摆臂+握手）
 *   - "raisearm"  → REQ_ACTION_UPLIMB_RAISEARM（抬手臂）
 *   - "aim"       → REQ_ACTION_UPLIMB_AIM（举枪瞄准+放枪）
 *   - "reset"     → REQ_ACTION_UPLIMB_RESET（上肢复位）
 *
 * @retval 0 成功；负值失败（如 OSAL_INVALID_ARGS：参数非法，OSAL_FAIL：封装或发布失败）
 *
 * @note
 * - 发布前会将 action_name 解析为对应动作码，并以 arm_type 作为 op 写入帧体
 * - 某些动作可能有安全前置条件（例如需站立、解除保险），由下游安全层判断
 */               
int32_t MotionControlProxy::uplimbMove(std::string action_name)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    
    /* arm_type： 1 左臂 2 右臂 3 双臂 */
    int32_t arm_type;
    int32_t action_cmd = 0;
    if (action_name == "swingarm") {
        action_cmd = REQ_ACTION_UPLIMB_SWINGARM;
        arm_type = 1;
    } else if (action_name == "wave") {
        action_cmd = REQ_ACTION_UPLIMB_WAVE;
        arm_type = 1;
    } else if (action_name == "handshake") {
        action_cmd = REQ_ACTION_UPLIMB_HANDSHAKE;
        arm_type = 1;
    } else if (action_name == "raisearm") {
        action_cmd = REQ_ACTION_UPLIMB_RAISEARM;
        arm_type = 1;
    } else if (action_name == "aim") {
        action_cmd = REQ_ACTION_UPLIMB_AIM;
        arm_type = 2;
    } else if (action_name == "reset") {
        action_cmd = REQ_ACTION_UPLIMB_RESET;
        arm_type = 3;
    } else {
        ret = OSAL_INVALID_ARGS;
        OSAL_IS_NEGTIVE_RETURN(ret);
    }
    
    ret = proxy->encaseActionRequest(action_cmd, arm_type, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);   

    return ret;
}

int32_t MotionControlProxy::uplimbMove(std::string action_name, int32_t arm_type)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    
    /* arm_type： 1 左臂 2 右臂 3 双臂 */
    
    int32_t action_cmd = REQ_ACTION_UPLIMB_SET;
    if (action_name == "swingarm") {
        arm_type = 1;
    } else if (action_name == "wave") {
        arm_type = 1;
    } else if (action_name == "handshake") {
        arm_type = 1;
    } else if (action_name == "raisearm") {
        arm_type = 1;
    } else if (action_name == "aim") {
        arm_type = 2;
    } else if (action_name == "reset") {
        
    } else {
        ret = OSAL_INVALID_ARGS;
        OSAL_IS_NEGTIVE_RETURN(ret);
    }
    
    params.hm_args.set_uppos(params.hm_args.get_posnum(action_name));
    ret = proxy->encaseActionRequest(action_cmd, arm_type, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);   

    return ret;
}

int32_t MotionControlProxy::neckMove(float pitch, float yaw)
{
    int32_t ret = 0;
    CBP::request_action_t params;
    UniProtoMsg outmsg;    
    
    int32_t action_cmd = REQ_ACTION_OPERATE_PL;
    int32_t action_op = ACTIONOP_SERVO_TURN;
    params.set_steerangle(0, pitch, yaw);
    ret = proxy->encaseActionRequest(action_cmd, action_op, params, outmsg);
    OSAL_IS_NEGTIVE_RETURN(ret);
    ret = proxy->comms_intf->convertAndPublish(EC_MOTION_CONTROL_ENTITY, (void*)&outmsg, sizeof(outmsg));
    OSAL_IS_NEGTIVE_RETURN(ret);   

    return ret;
}
/*************************************************** 具体设备的工厂类与构造函数实现（组合 BaseEntity） */

/* AiAlgorithm */
AiAlgorithmProxy::AiAlgorithmProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_AI_ALGORITHM_ENTITY);
}
AiAlgorithmEntity::AiAlgorithmEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<AiAlgorithmProxy> AiAlgorithmFactory::createProxy(int32_t self_index_) {
    return std::make_shared<AiAlgorithmProxy>(self_index_);
}
std::shared_ptr<AiAlgorithmEntity> AiAlgorithmFactory::createEntity(int32_t self_index_) {
    return std::make_shared<AiAlgorithmEntity>(self_index_);
}

/* MotionControl */
MotionControlProxy::MotionControlProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_MOTION_CONTROL_ENTITY);
}
MotionControlEntity::MotionControlEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<MotionControlProxy> MotionControlFactory::createProxy(int32_t self_index_) {
    // 初始化 BaseProxy，绑定操作者索引 (self_index_) 和目标设备索引 (MOTION_CONTROL_ENTITY)
    return std::make_shared<MotionControlProxy>(self_index_);
}
std::shared_ptr<MotionControlEntity> MotionControlFactory::createEntity(int32_t self_index_) {
    return std::make_shared<MotionControlEntity>(self_index_);
}

/* PayloadControl */
PayloadControlProxy::PayloadControlProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_PAYLOAD_CONTROL_ENTITY);
}
PayloadControlEntity::PayloadControlEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<PayloadControlProxy> PayloadControlFactory::createProxy(int32_t self_index_) {
    return std::make_shared<PayloadControlProxy>(self_index_);
}
std::shared_ptr<PayloadControlEntity> PayloadControlFactory::createEntity(int32_t self_index_) {
    return std::make_shared<PayloadControlEntity>(self_index_);
}

/* SensorSs */
SensorSsProxy::SensorSsProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_SENSOR_SS_ENTITY);
}
SensorSsEntity::SensorSsEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<SensorSsProxy> SensorSsFactory::createProxy(int32_t self_index_) {
    return std::make_shared<SensorSsProxy>(self_index_);
}
std::shared_ptr<SensorSsEntity> SensorSsFactory::createEntity(int32_t self_index_) {
    return std::make_shared<SensorSsEntity>(self_index_);
}

/* AppSs */
AppSsProxy::AppSsProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_APP_SS_ENTITY);
}
AppSsEntity::AppSsEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<AppSsProxy> AppSsFactory::createProxy(int32_t self_index_) {
    return std::make_shared<AppSsProxy>(self_index_);
}
std::shared_ptr<AppSsEntity> AppSsFactory::createEntity(int32_t self_index_) {
    return std::make_shared<AppSsEntity>(self_index_);
}

/* AutoxSs */
AutoxSsProxy::AutoxSsProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_AUTOX_SS_ENTITY);
}
AutoxSsEntity::AutoxSsEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<AutoxSsProxy> AutoxSsFactory::createProxy(int32_t self_index_) {
    return std::make_shared<AutoxSsProxy>(self_index_);
}
std::shared_ptr<AutoxSsEntity> AutoxSsFactory::createEntity(int32_t self_index_) {
    return std::make_shared<AutoxSsEntity>(self_index_);
}

/* WeaponControl */
WeaponControlProxy::WeaponControlProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_WEAPON_CONTROL_ENTITY);
}
WeaponControlEntity::WeaponControlEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<WeaponControlProxy> WeaponControlFactory::createProxy(int32_t self_index_) {
    return std::make_shared<WeaponControlProxy>(self_index_);
}
std::shared_ptr<WeaponControlEntity> WeaponControlFactory::createEntity(int32_t self_index_) {
    return std::make_shared<WeaponControlEntity>(self_index_);
}

/* BrainControl */
BrainControlProxy::BrainControlProxy(int32_t self_index_) {
    proxy = std::make_shared<BaseProxy>(self_index_, EC_BRAIN_CONTROL_ENTITY);
}
BrainControlEntity::BrainControlEntity(int32_t self_index_) {
    entity = std::make_shared<BaseEntity>(self_index_);
}
std::shared_ptr<BrainControlProxy> BrainControlFactory::createProxy(int32_t self_index_) {
    return std::make_shared<BrainControlProxy>(self_index_);
}
std::shared_ptr<BrainControlEntity> BrainControlFactory::createEntity(int32_t self_index_) {
    return std::make_shared<BrainControlEntity>(self_index_);
}

/*************************************************************************
 * 装备聚合层实现
 *************************************************************************/

void Equipment::initCommonComponents() {
    ai_proxy      = AiAlgorithmFactory::createProxy(self_index);
    motion_proxy  = MotionControlFactory::createProxy(self_index);
    payload_proxy = PayloadControlFactory::createProxy(self_index);
    sensor_proxy  = SensorSsFactory::createProxy(self_index);
    app_proxy     = AppSsFactory::createProxy(self_index);
    autox_proxy   = AutoxSsFactory::createProxy(self_index);
    weapon_proxy  = WeaponControlFactory::createProxy(self_index);
    brain_proxy   = BrainControlFactory::createProxy(self_index);
}

QuadrupedRobot::QuadrupedRobot(int32_t idx) : Equipment(idx) {
    initCommonComponents();
    // 四足机器狗特有初始化...
}

WheeledVehicle::WheeledVehicle(int32_t idx) : Equipment(idx) {
    initCommonComponents();
    // 轮式车辆特有初始化...
}

TrackedVehicle::TrackedVehicle(int32_t idx) : Equipment(idx) {
    initCommonComponents();
    // 履带式车辆特有初始化...
}

ChainRobot::ChainRobot(int32_t idx) : Equipment(idx) {
    initCommonComponents();
    // 链式机器人特有初始化...
}

HumanoidRobot::HumanoidRobot(int32_t idx) : Equipment(idx) {
    initCommonComponents();
}


#endif
