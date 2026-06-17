#include "CANInterface.h"
#include "ControlManager.h"
#include "FeedbackProcessor.h"
#include "SystemConfig.h"
#include "Log.h"

#include "bean/UniProtoMsg.hpp"
#include "bean/lcm_type.hpp"
#include "interface/LcmInterface.hpp"
#include "interface/LcmProtocol.hpp"

#include <algorithm>
#include <atomic>
#include <csignal>
#include <chrono>
#include <cstring>
#include <pthread.h>
#include <string>
#include <thread>

using namespace TrackedVehicleCAN;

struct FeedbackSnapshot {
    bool valid = false;
    bool ready = false;
    float linear_velocity = 0.0f;
    float angular_velocity = 0.0f;
    float current = 0.0f;
    float voltage = 0.0f;
    uint8_t soc = 0;
    uint8_t fault_level = 0;
    uint8_t fault_code = 0;
};

struct ControlState {
    std::shared_ptr<ControlManager> control_manager;
    std::atomic<int> last_gear{static_cast<int>(VehicleGear::PARK)};
    std::atomic<bool> last_gear_valid{false};
    // When false, actions are acknowledged but no CAN frames are sent.
    std::atomic<bool> can_available{false};
};

static std::atomic<bool> g_running(true);

static void cmdRequestCallback(const lcm::ReceiveBuffer* /*rbuf*/,
                               const std::string& /*channel*/,
                               const lcm_type::cmd_request_t* /*preq_msg_*/) {
}

static void startSignalWatcher() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    // Block signals in this thread (and future threads) so sigwait can handle them.
    pthread_sigmask(SIG_BLOCK, &mask, nullptr);
    std::thread([mask]() {
        int sig = 0;
        if (sigwait(&mask, &sig) == 0) {
            g_running = false;
        }
    }).detach();
}

static FeedbackSnapshot getFeedbackSnapshot(FeedbackProcessor& feedback_processor) {
    FeedbackSnapshot snapshot;
    snapshot.valid = feedback_processor.isFeedbackValid();
    if (!snapshot.valid) {
        return snapshot;
    }

    snapshot.ready = feedback_processor.getReadyStatus();
    snapshot.current = static_cast<float>(feedback_processor.getCurrentFeedback());
    snapshot.voltage = static_cast<float>(feedback_processor.getVoltageFeedback());
    snapshot.soc = feedback_processor.getSOCFeedback();
    snapshot.linear_velocity = feedback_processor.getSpeed();
    snapshot.angular_velocity = feedback_processor.getAngularVelocity();
    snapshot.fault_level = static_cast<uint8_t>(feedback_processor.getFaultLevel());
    snapshot.fault_code = feedback_processor.getFaultCode();
    return snapshot;
}

static VehicleGear gearFromSpeed(float speed) {
    // Map signed speed to a gear for feedback reporting.
    if (speed > 0.001f) {
        return VehicleGear::FORWARD;
    }
    if (speed < -0.001f) {
        return VehicleGear::REVERSE;
    }
    return VehicleGear::PARK;
}

static bool mapRequestedVehicleMode(int32_t requested_mode, VehicleMode& vehicle_mode) {
    switch (requested_mode) {
        case REQ_ACTION_MODENORMAL:
            vehicle_mode = VehicleMode::NORMAL;
            return true;
        case REQ_ACTION_MODEUWB:
            vehicle_mode = VehicleMode::UWB;
            return true;
        case REQ_ACTION_MODEAUTO:
            vehicle_mode = VehicleMode::AUTO;
            return true;
        case REQ_ACTION_MODESLIENT:
            vehicle_mode = VehicleMode::SILENT;
            return true;
        default:
            return false;
    }
}

static int32_t getMcStatus(const FeedbackSnapshot& snapshot, const ControlState& control_state) {
    const bool has_gear = control_state.last_gear_valid.load();
    if (!snapshot.valid) {
        if (!has_gear) {
            return MC_ROBOT_STATUS_INVALID;
        }
    } else if (!snapshot.ready) {
        return MC_ROBOT_STATUS_INVALID;
    }

    if (!has_gear) {
        return MC_VEHICLE_STATUS_STARTED;
    }

    const auto gear = static_cast<VehicleGear>(control_state.last_gear.load());
    switch (gear) {
        case VehicleGear::FORWARD:
            return MC_VEHICLE_STATUS_GEAR_D;
        case VehicleGear::REVERSE:
            return MC_VEHICLE_STATUS_GEAR_R;
        case VehicleGear::NEUTRAL:
            return MC_VEHICLE_STATUS_GEAR_N;
        case VehicleGear::PARK:
            return MC_VEHICLE_STATUS_GEAR_P;
        default:
            break;
    }

    return MC_VEHICLE_STATUS_STARTED;
}

static void fillLcmArrays(const FeedbackSnapshot& snapshot,
                          float vel_linear[3],
                          float vel_steer[3],
                          double location[MAX_MCLOCATION_INFONUM],
                          float battery[MAX_BATTERY_INFONUM]) {
    std::fill_n(vel_linear, 3, 0.0f);
    std::fill_n(vel_steer, 3, 0.0f);
    std::fill_n(location, MAX_MCLOCATION_INFONUM, 0.0);
    std::fill_n(battery, MAX_BATTERY_INFONUM, 0.0f);

    if (!snapshot.valid) {
        return;
    }               

    vel_linear[0] = snapshot.linear_velocity;
    vel_steer[0] = snapshot.angular_velocity;

    battery[0] = static_cast<float>(snapshot.soc);
    battery[1] = snapshot.voltage;
    battery[2] = snapshot.current;
    battery[4] = static_cast<float>(snapshot.fault_level);
    battery[5] = static_cast<float>(snapshot.fault_code);
}

static void buildLcmQueryResp(const UniProtoMsgHead& resp_head,
                              const UniProtoMsgTail& resp_tail,
                              const FeedbackSnapshot& snapshot,
                              const ControlState& control_state,
                              UniProtoMsg& req_msg,
                              lcm_type::cmd_response_t& lcm_respmsg) {
    int dest = 0;
    int source = 0;
    int cmd = 0;
    int op = 0;
    req_msg.get_dest(dest);
    req_msg.get_source(source);
    req_msg.get_cmdop(cmd, op);

    float vel_linear[3];
    float vel_steer[3];
    double location[MAX_MCLOCATION_INFONUM];
    float battery[MAX_BATTERY_INFONUM];
    fillLcmArrays(snapshot, vel_linear, vel_steer, location, battery);

    int32_t mc_status = getMcStatus(snapshot, control_state);

    UniProtoMsg resp_msg;
    LcmProtoMsgDirector lcm_director;
    resp_msg.init();
    resp_msg.set_head(resp_head);
    resp_msg.set_tail(resp_tail);
    resp_msg.set_dest(source);
    resp_msg.set_source(dest);
    resp_msg.set_cmdop(cmd, op);
    resp_msg.set_mcdev_info(mc_status, vel_linear, vel_steer, location, battery);
    lcm_director.buildRespmsg(resp_msg, (void*)&lcm_respmsg);
}

static void buildLcmActionResp(const UniProtoMsgHead& resp_head,
                               const UniProtoMsgTail& resp_tail,
                               UniProtoMsg& req_msg,
                               lcm_type::cmd_response_t& lcm_respmsg) {
    int dest = 0;
    int source = 0;
    int cmd = 0;
    int op = 0;
    req_msg.get_dest(dest);
    req_msg.get_source(source);
    req_msg.get_cmdop(cmd, op);

    UniProtoMsg resp_msg;
    LcmProtoMsgDirector lcm_director;
    resp_msg.init();
    resp_msg.set_head(resp_head);
    resp_msg.set_tail(resp_tail);
    resp_msg.set_dest(source);
    resp_msg.set_source(dest);
    resp_msg.set_cmdop(cmd, op);

    if (resp_msg.resp_body != nullptr) {
        auto* resp_action = static_cast<CBP::response_action_t*>(resp_msg.resp_body);
        resp_action->set_dmtype(lcm_type::req_types_t::MOTIONCTRL_DEVICE_VEH);
        resp_action->set_dmseq(0);
    }

    lcm_director.buildRespmsg(resp_msg, (void*)&lcm_respmsg);
}

static void buildLcmSpecResp(const UniProtoMsgHead& resp_head,
                             const UniProtoMsgTail& resp_tail,
                             UniProtoMsg& req_msg,
                             lcm_type::cmd_response_t& lcm_respmsg) {
    int dest = 0;
    int source = 0;
    int cmd = 0;
    int op = 0;
    req_msg.get_dest(dest);
    req_msg.get_source(source);
    req_msg.get_cmdop(cmd, op);

    UniProtoMsg resp_msg;
    LcmProtoMsgDirector lcm_director;
    resp_msg.init();
    resp_msg.set_head(resp_head);
    resp_msg.set_tail(resp_tail);
    resp_msg.set_dest(source);
    resp_msg.set_source(dest);
    resp_msg.set_cmdop(cmd, op);
    lcm_director.buildRespmsg(resp_msg, (void*)&lcm_respmsg);
}

static void lcmRequestThread(LcmInterface& lcm_intf,
                             FeedbackProcessor& feedback_processor,
                             ControlState& control_state,
                             const UniProtoMsgHead& resp_head,
                             const UniProtoMsgTail& resp_tail) {
    GetTopicReqMsg reqmsg;
    int32_t topic_index_cmd_request = -1;
    lcm_intf.getTopicIndex(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, &topic_index_cmd_request);
    reqmsg.topic_index = topic_index_cmd_request;
    int size_ = 0;

    while (g_running && lcm_intf.isok()) {
        if (lcm_intf.Ioctl(INTFOPS_GET_TOPIC_REQMSG, &reqmsg, &size_) == OSAL_SUCCESS) {
            lcm_type::cmd_request_t* lcm_request = &reqmsg.msg;
            UniProtoMsg req_msg;
            LcmProtoMsgDirector lcm_director;
            req_msg.init();
            lcm_director.debuildReqmsg((void*)lcm_request, req_msg);

            int cmd = 0;
            int op = 0;
            req_msg.get_cmdop(cmd, op);
            (void)op;

            if (lcm_request->cmd_type == REQ_TYPE_QUERY) {
                if (cmd != REQ_QUERY_STATE_MC) {
                    continue;
                }

                FeedbackSnapshot snapshot = getFeedbackSnapshot(feedback_processor);
                lcm_type::cmd_response_t lcm_respmsg;
                buildLcmQueryResp(resp_head, resp_tail, snapshot, control_state, req_msg, lcm_respmsg);
                lcm_intf.Publish(LCM_TOPIC_CMD_RESPONSE_FROM_MOVECONTROL,
                                 (void*)&lcm_respmsg,
                                 sizeof(lcm_respmsg));
                continue;
            }

            if (lcm_request->cmd_type == REQ_TYPE_SPEC) {
                bool spec_ok = true;
                int32_t resp_code = 1;
                std::string result = "RECEIVED";
                const bool can_available = control_state.can_available.load();

                switch (cmd) {
                    case REQ_SPEC_ENTER_EMGY_MC: {
                        int32_t emergency_flag = 0;
                        req_msg.get_emergency(emergency_flag);
                        if (emergency_flag != 1) {
                            spec_ok = false;
                            resp_code = -1;
                            result = "INVALID_EMERGENCY_FLAG";
                            break;
                        }

                        if (can_available && control_state.control_manager) {
                            spec_ok = control_state.control_manager->sendEmergencyStop();
                        } else {
                            LOG_WARN_THROTTLE(2.0, "Dry-run: received ENTER_EMGY_MC, CAN not available");
                            result = "RECEIVED_NO_CAN";
                        }

                        control_state.last_gear.store(static_cast<int>(VehicleGear::PARK));
                        control_state.last_gear_valid.store(true);
                        break;
                    }
                    default:
                        spec_ok = false;
                        resp_code = -1;
                        result = "UNSUPPORTED";
                        break;
                }

                if (!spec_ok && resp_code == 1) {
                    resp_code = -1;
                    result = "FAILED";
                }

                UniProtoMsgTail spec_tail = resp_tail;
                spec_tail.resp_code = resp_code;
                spec_tail.result = result;

                lcm_type::cmd_response_t lcm_respmsg;
                buildLcmSpecResp(resp_head, spec_tail, req_msg, lcm_respmsg);
                lcm_intf.Publish(LCM_TOPIC_CMD_RESPONSE_FROM_MOVECONTROL,
                                 (void*)&lcm_respmsg,
                                 sizeof(lcm_respmsg));
                continue;
            }

            if (lcm_request->cmd_type != REQ_TYPE_ACTION) {
                continue;
            }

            // Action requests: send CAN when available, otherwise ack in dry-run mode.
            bool action_ok = true;
            int32_t resp_code = 1;
            std::string result = "RECEIVED";
            const bool can_available = control_state.can_available.load();

            switch (cmd) {
                case REQ_ACTION_MOVE_VEH: {
                    float vx = 0.0f;
                    float vy = 0.0f;
                    float vz = 0.0f;
                    float sx = 0.0f;
                    float sy = 0.0f;
                    float sz = 0.0f;
                    req_msg.get_vellinear(vx, vy, vz);
                    req_msg.get_velsteer(sx, sy, sz);
                    (void)vy;
                    (void)vz;
                    (void)sx;
                    (void)sy;

                    if (can_available && control_state.control_manager) {
                        const bool speed_ok = control_state.control_manager->sendSpeedControl(vx);
                        const bool steer_ok = control_state.control_manager->sendSteerControl(sz);
                        action_ok = speed_ok && steer_ok;
                    } else {
                        LOG_WARN_THROTTLE(2.0, "Dry-run: received MOVE_VEH, CAN not available");
                        result = "RECEIVED_NO_CAN";
                    }
                    control_state.last_gear.store(static_cast<int>(gearFromSpeed(vx)));
                    control_state.last_gear_valid.store(true);
                    break;
                }
                case REQ_ACTION_SHIFT_D:
                    if (can_available && control_state.control_manager) {
                        action_ok = control_state.control_manager->setGear(VehicleGear::FORWARD);
                    } else {
                        LOG_WARN_THROTTLE(2.0, "Dry-run: received SHIFT_D, CAN not available");
                        result = "RECEIVED_NO_CAN";
                    }
                    control_state.last_gear.store(static_cast<int>(VehicleGear::FORWARD));
                    control_state.last_gear_valid.store(true);
                    break;
                case REQ_ACTION_SHIFT_P:
                    if (can_available && control_state.control_manager) {
                        action_ok = control_state.control_manager->setGear(VehicleGear::PARK);
                    } else {
                        LOG_WARN_THROTTLE(2.0, "Dry-run: received SHIFT_P, CAN not available");
                        result = "RECEIVED_NO_CAN";
                    }
                    control_state.last_gear.store(static_cast<int>(VehicleGear::PARK));
                    control_state.last_gear_valid.store(true);
                    break;
                case REQ_ACTION_SHIFT_N:
                    if (can_available && control_state.control_manager) {
                        action_ok = control_state.control_manager->setGear(VehicleGear::NEUTRAL);
                    } else {
                        LOG_WARN_THROTTLE(2.0, "Dry-run: received SHIFT_N, CAN not available");
                        result = "RECEIVED_NO_CAN";
                    }
                    control_state.last_gear.store(static_cast<int>(VehicleGear::NEUTRAL));
                    control_state.last_gear_valid.store(true);
                    break;
                case REQ_ACTION_SHIFT_R:
                    if (can_available && control_state.control_manager) {
                        action_ok = control_state.control_manager->setGear(VehicleGear::REVERSE);
                    } else {
                        LOG_WARN_THROTTLE(2.0, "Dry-run: received SHIFT_R, CAN not available");
                        result = "RECEIVED_NO_CAN";
                    }
                    control_state.last_gear.store(static_cast<int>(VehicleGear::REVERSE));
                    control_state.last_gear_valid.store(true);
                    break;
                case REQ_ACTION_MODE_SET: {
                    int32_t mode = 0;
                    int32_t remote_flag = 0;
                    VehicleMode vehicle_mode = VehicleMode::NORMAL;
                    bool has_mode_change = false;
                    if (req_msg.req_body != nullptr) {
                        const auto* action_body = static_cast<CBP::request_action_t*>(req_msg.req_body);
                        mode = action_body->veh_args.mode;
                        remote_flag = action_body->veh_args.remote_flag;
                    } else {
                        action_ok = false;
                        resp_code = -1;
                        result = "MISSING_ACTION_BODY";
                        break;
                    }

                    // if (remote_flag != 0 && remote_flag != 1 && remote_flag != 2) {
                    //     action_ok = false;
                    //     resp_code = -1;
                    //     result = "INVALID_REMOTE_FLAG";
                    //     break;
                    // }

                    if (mode != 0) {
                        has_mode_change = mapRequestedVehicleMode(mode, vehicle_mode);
                    }

                    if (mode != 0 && !has_mode_change) {
                        action_ok = false;
                        resp_code = -1;
                        result = "INVALID_MODE";
                        break;
                    }

                    if (can_available && control_state.control_manager) {
                        if (remote_flag == 1 || remote_flag == 2) {
                            action_ok = control_state.control_manager->sendRemoteEnable(remote_flag == 1);
                        }
                        if (action_ok && has_mode_change) {
                            action_ok = control_state.control_manager->setMode(vehicle_mode);
                        }
                    } else {
                        LOG_WARN_THROTTLE(2.0,
                                          "Dry-run: received MODE_SET(mode=%d, remote_flag=%d), CAN not available",
                                          mode,
                                          remote_flag);
                        result = "RECEIVED_NO_CAN";
                    }
                    break;
                }
                default:
                    action_ok = false;
                    resp_code = -1;
                    result = "UNSUPPORTED";
                    break;
            }

            if (!action_ok && resp_code == 1) {
                resp_code = -1;
                result = "FAILED";
            }

            UniProtoMsgTail action_tail = resp_tail;
            action_tail.resp_code = resp_code;
            action_tail.result = result;

            lcm_type::cmd_response_t lcm_respmsg;
            buildLcmActionResp(resp_head, action_tail, req_msg, lcm_respmsg);
            lcm_intf.Publish(LCM_TOPIC_CMD_RESPONSE_FROM_MOVECONTROL,
                             (void*)&lcm_respmsg,
                             sizeof(lcm_respmsg));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
}

int main(int argc, char** argv) {
    startSignalWatcher();

    SystemConfig config;
    // 默认配置为can 0 接口也可以通过命令行参数指定
    if (argc > 1) {
        config.can_interface = argv[1];
    }

    auto can_interface = std::make_shared<CANInterface>();
    // If CAN is not available, keep running in dry-run mode for LCM validation.
    const bool can_ok = can_interface->initialize(config.can_interface);
    if (!can_ok) {
        LOG_WARN("CAN interface not available: %s, running in dry-run mode", config.can_interface.c_str());
    }

    auto feedback_processor = std::make_shared<FeedbackProcessor>(can_interface);
    if (!feedback_processor->initialize(config)) {
        LOG_ERROR("Feedback processor initialization failed");
        return -1;
    }
    if (can_ok) {
        if (!feedback_processor->start()) {
            LOG_ERROR("Feedback processor start failed");
            return -1;
        }
    }

    ControlState control_state;
    control_state.can_available.store(can_ok);
    if (can_ok) {
        auto control_manager = std::make_shared<ControlManager>(can_interface);
        if (!control_manager->initialize(config)) {
            LOG_ERROR("Control manager initialization failed");
            return -1;
        }
        control_state.control_manager = control_manager;
    }

    UniProtoMsgHead resp_head(DEVICE_TYPE_VEHICLE,
                              1,
                              "tracked_vehicle",
                              EC_MOTION_CONTROL_ENTITY,
                              EC_REMOTE_CONTROL_ENTITY,
                              0,
                              0,
                              0,
                              UNI_RESPONSE_MSG);
    UniProtoMsgTail resp_tail(2, "SUCCESS", 0, 109);

    LcmInterface lcm_intf;
    lcm_intf.Init("udpm://239.255.76.67:7667?ttl=1", LCM_LIBRARY_VERSION, LCM_PROTOCOL_VERSION);
    lcm_intf.Open();
    lcm_intf.SetCallback(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, (void*)cmdRequestCallback);
    lcm_intf.Subscribe();

    std::thread lcm_thread(lcmRequestThread,
                           std::ref(lcm_intf),
                           std::ref(*feedback_processor),
                           std::ref(control_state),
                           std::cref(resp_head),
                           std::cref(resp_tail));

    LOG_INFO("Tracked LCM node running, CAN=%s", config.can_interface.c_str());

    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    g_running = false;
    
    feedback_processor->stop();
    can_interface->close();
    lcm_intf.Close();

    if (lcm_thread.joinable()) {
        lcm_thread.join();
    }



    return 0;
}
