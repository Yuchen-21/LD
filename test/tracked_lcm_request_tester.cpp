#include "base_macro.hpp"
#include "bean/UniProtoMsg.hpp"
#include "bean/lcm_type.hpp"
#include "interface/LcmProtocol.hpp"

#include "lcm/lcm-cpp.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <termios.h>
#include <thread>
#include <unistd.h>

namespace {

enum class StreamCommand {
    NONE = 0,
    MOVE_FORWARD,
    MOVE_REVERSE,
    TURN_LEFT,
    TURN_RIGHT
};

std::atomic<bool> g_running(true);

class ScopedTerminalRawMode {
public:
    ScopedTerminalRawMode() : active_(false) {
        if (tcgetattr(STDIN_FILENO, &original_) == 0) {
            struct termios raw = original_;
            raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
            raw.c_cc[VMIN] = 1;
            raw.c_cc[VTIME] = 0;
            if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0) {
                active_ = true;
            }
        }
    }

    ~ScopedTerminalRawMode() {
        if (active_) {
            tcsetattr(STDIN_FILENO, TCSANOW, &original_);
        }
    }

private:
    struct termios original_;
    bool active_;
};

class TrackedLcmRequestTester {
public:
    TrackedLcmRequestTester()
        : lcm_("udpm://239.255.76.67:7667?ttl=1"),
          active_stream_(StreamCommand::NONE) {
    }

    bool initialize() {
        if (!lcm_.good()) {
            std::cerr << "LCM init failed" << std::endl;
            return false;
        }

        lcm_.subscribe(LCM_TOPIC_CMD_RESPONSE_FROM_MOVECONTROL,
                       &TrackedLcmRequestTester::onResponse,
                       this);
        return true;
    }

    void run() {
        printHelp();

        std::thread rx_thread(&TrackedLcmRequestTester::responseLoop, this);
        std::thread tx_thread(&TrackedLcmRequestTester::streamLoop, this);

        ScopedTerminalRawMode raw_mode;
        while (g_running.load()) {
            char key = 0;
            const ssize_t nread = read(STDIN_FILENO, &key, 1);
            if (nread <= 0) {
                continue;
            }

            if (key == 27) {
                g_running = false;
                break;
            }

            handleKey(key);
        }

        active_stream_.store(StreamCommand::NONE);

        if (tx_thread.joinable()) {
            tx_thread.join();
        }
        if (rx_thread.joinable()) {
            rx_thread.join();
        }
    }

private:
    void printHelp() const {
        std::cout << "\n========== tracked_lcm_node LCM tester ==========\n";
        std::cout << "用途: 向 " << LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL
                  << " 发送测试请求，并监听 "
                  << LCM_TOPIC_CMD_RESPONSE_FROM_MOVECONTROL
                  << " 的响应。\n\n";
        std::cout << "按键说明:\n";
        std::cout << "  h : 显示帮助\n";
        std::cout << "  q : 单次发送 查询底盘状态 REQ_QUERY_STATE_MC\n";
        std::cout << "  w : 持续发送 前进 MOVE_VEH\n";
        std::cout << "  s : 持续发送 后退 MOVE_VEH\n";
        std::cout << "  a : 持续发送 左转 MOVE_VEH\n";
        std::cout << "  d : 持续发送 右转 MOVE_VEH\n";
        std::cout << "  空格 : 停止持续发送，并补发一帧 0 速度\n";
        std::cout << "  1 : 单次发送 挂P档\n";
        std::cout << "  2 : 单次发送 挂D档\n";
        std::cout << "  3 : 单次发送 挂N档\n";
        std::cout << "  4 : 单次发送 挂R档\n";
        std::cout << "  e : 单次发送 急停 REQ_SPEC_ENTER_EMGY_MC\n";
        std::cout << "  r : 单次发送 开启远控 REQ_ACTION_MODE_SET\n";
        std::cout << "  f : 单次发送 关闭远控 REQ_ACTION_MODE_SET\n";
        std::cout << "  n : 单次发送 普通模式 REQ_ACTION_MODENORMAL\n";
        std::cout << "  u : 单次发送 UWB模式 REQ_ACTION_MODEUWB\n";
        std::cout << "  t : 单次发送 自动模式 REQ_ACTION_MODEAUTO\n";
        std::cout << "  m : 单次发送 静默模式 REQ_ACTION_MODESLIENT\n";
        std::cout << "  Esc : 退出程序\n";
        std::cout << "===============================================\n";
    }

    void handleKey(char key) {
        switch (key) {
            case 'h':
            case 'H':
                printHelp();
                break;
            case 'q':
            case 'Q':
                publishQueryState();
                break;
            case 'w':
            case 'W':
                startStream(StreamCommand::MOVE_FORWARD, "持续前进");
                break;
            case 's':
            case 'S':
                startStream(StreamCommand::MOVE_REVERSE, "持续后退");
                break;
            case 'a':
            case 'A':
                startStream(StreamCommand::TURN_LEFT, "持续左转");
                break;
            case 'd':
            case 'D':
                startStream(StreamCommand::TURN_RIGHT, "持续右转");
                break;
            case ' ':
                stopStream();
                break;
            case '1':
                publishAction(REQ_ACTION_SHIFT_P, 0);
                break;
            case '2':
                publishAction(REQ_ACTION_SHIFT_D, 0);
                break;
            case '3':
                publishAction(REQ_ACTION_SHIFT_N, 0);
                break;
            case '4':
                publishAction(REQ_ACTION_SHIFT_R, 0);
                break;
            case 'e':
            case 'E':
                publishEmergencyStop();
                break;
            case 'r':
            case 'R':
                publishModeSet(0, 1);
                break;
            case 'f':
            case 'F':
                publishModeSet(0, 2);
                break;
            case 'n':
            case 'N':
                publishModeSet(REQ_ACTION_MODENORMAL, 0);
                break;
            case 'u':
            case 'U':
                publishModeSet(REQ_ACTION_MODEUWB, 0);
                break;
            case 't':
            case 'T':
                publishModeSet(REQ_ACTION_MODEAUTO, 0);
                break;
            case 'm':
            case 'M':
                publishModeSet(REQ_ACTION_MODESLIENT, 0);
                break;
            default:
                std::cout << "[KEY] 未绑定按键: '" << key << "'" << std::endl;
                break;
        }
    }

    void startStream(StreamCommand command, const std::string& description) {
        active_stream_.store(command);
        std::cout << "[STREAM] " << description << "，按空格停止" << std::endl;
    }

    void stopStream() {
        active_stream_.store(StreamCommand::NONE);
        publishMove(0.0f, 0.0f);
        std::cout << "[STREAM] 已停止，并发送 0 速度指令" << std::endl;
    }

    void streamLoop() {
        while (g_running.load()) {
            switch (active_stream_.load()) {
                case StreamCommand::MOVE_FORWARD:
                    publishMove(0.6f, 0.0f);
                    break;
                case StreamCommand::MOVE_REVERSE:
                    publishMove(-0.4f, 0.0f);
                    break;
                case StreamCommand::TURN_LEFT:
                    publishMove(0.0f, 0.5f);
                    break;
                case StreamCommand::TURN_RIGHT:
                    publishMove(0.0f, -0.5f);
                    break;
                case StreamCommand::NONE:
                default:
                    break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    void responseLoop() {
        while (g_running.load()) {
            lcm_.handleTimeout(100);
        }
    }

    UniProtoMsgHead makeRequestHead(int32_t cmd_type) const {
        UniProtoMsgHead head;
        head.set_cmdtype(cmd_type);
        head.set_msgtype(UNI_REQUEST_MSG);
        head.set_dest(EC_MOTION_CONTROL_ENTITY);
        head.set_source(EC_REMOTE_CONTROL_ENTITY);
        return head;
    }

    void publishMove(float vx, float yaw_rate) {
        UniProtoMsg msg;
        UniProtoMsgTail tail;
        LcmProtoMsgDirector director;
        lcm_type::cmd_request_t req_msg;

        msg.init(makeRequestHead(REQ_TYPE_ACTION), tail);
        msg.set_cmdop(REQ_ACTION_MOVE_VEH, 0);
        if (msg.req_body != nullptr) {
            auto* action = static_cast<CBP::request_action_t*>(msg.req_body);
            action->set_vellinear(vx, 0.0f, 0.0f);
            action->set_velsteer(0.0f, 0.0f, yaw_rate);
        }

        director.buildReqmsg(msg, &req_msg);
        lcm_.publish(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, &req_msg);
        std::cout << "[SEND] MOVE_VEH vx=" << vx << " yaw=" << yaw_rate << std::endl;
    }

    void publishAction(int32_t cmd, int32_t op) {
        UniProtoMsg msg;
        UniProtoMsgTail tail;
        LcmProtoMsgDirector director;
        lcm_type::cmd_request_t req_msg;

        msg.init(makeRequestHead(REQ_TYPE_ACTION), tail);
        msg.set_cmdop(cmd, op);
        director.buildReqmsg(msg, &req_msg);
        lcm_.publish(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, &req_msg);
        std::cout << "[SEND] ACTION cmd=" << cmd << " op=" << op << std::endl;
    }

    void publishQueryState() {
        UniProtoMsg msg;
        UniProtoMsgTail tail;
        LcmProtoMsgDirector director;
        lcm_type::cmd_request_t req_msg;

        msg.init(makeRequestHead(REQ_TYPE_QUERY), tail);
        msg.set_cmdop(REQ_QUERY_STATE_MC, 0);
        director.buildReqmsg(msg, &req_msg);
        lcm_.publish(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, &req_msg);
        std::cout << "[SEND] QUERY_STATE_MC" << std::endl;
    }

    void publishEmergencyStop() {
        UniProtoMsg msg;
        UniProtoMsgTail tail;
        LcmProtoMsgDirector director;
        lcm_type::cmd_request_t req_msg;

        msg.init(makeRequestHead(REQ_TYPE_SPEC), tail);
        msg.set_cmdop(REQ_SPEC_ENTER_EMGY_MC, 0);
        if (msg.req_body != nullptr) {
            auto* spec = static_cast<CBP::request_spec_t*>(msg.req_body);
            spec->set_emergency(1);
        }

        director.buildReqmsg(msg, &req_msg);
        lcm_.publish(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, &req_msg);
        std::cout << "[SEND] SPEC_ENTER_EMGY_MC" << std::endl;
    }

    void publishModeSet(int32_t mode, int32_t remote_flag) {
        UniProtoMsg msg;
        UniProtoMsgTail tail;
        LcmProtoMsgDirector director;
        lcm_type::cmd_request_t req_msg;

        msg.init(makeRequestHead(REQ_TYPE_ACTION), tail);
        msg.set_cmdop(REQ_ACTION_MODE_SET, 0);
        if (msg.req_body != nullptr) {
            auto* action = static_cast<CBP::request_action_t*>(msg.req_body);
            action->set_vehargs(mode, remote_flag);
        }

        director.buildReqmsg(msg, &req_msg);
        lcm_.publish(LCM_TOPIC_CMD_REQUEST_TO_MOVECONTROL, &req_msg);
        std::cout << "[SEND] MODE_SET mode=" << mode
                  << " remote_flag=" << remote_flag << std::endl;
    }

    void onResponse(const lcm::ReceiveBuffer*,
                    const std::string& channel,
                    const lcm_type::cmd_response_t* response) {
        if (response == nullptr) {
            return;
        }

        UniProtoMsg msg;
        LcmProtoMsgDirector director;
        msg.init();
        director.debuildRespmsg((void*)response, msg);

        int cmd = 0;
        int op = 0;
        msg.get_cmdop(cmd, op);

        int32_t dev_type = 0;
        int32_t dev_seq = 0;
        int32_t dest = 0;
        int32_t source = 0;
        int32_t cmd_type = 0;
        int32_t msg_type = 0;
        std::string dev_name;
        msg.get_head(dev_type, dev_seq, dev_name, dest, source, cmd_type, msg_type);

        UniProtoMsgTail tail;
        msg.get_tail(tail);

        std::cout << "[RESP] channel=" << channel
                  << " cmd_type=" << cmd_type
                  << " cmd=" << cmd
                  << " op=" << op
                  << " resp_code=" << tail.resp_code
                  << " result=" << tail.result
                  << " source=" << source
                  << " dest=" << dest
                  << std::endl;

        if (cmd_type == REQ_TYPE_QUERY && cmd == REQ_QUERY_STATE_MC) {
            int32_t mc_status = 0;
            float vel_linear[3] = {0.0f, 0.0f, 0.0f};
            float vel_steer[3] = {0.0f, 0.0f, 0.0f};
            double location[MAX_MCLOCATION_INFONUM];
            float battery[MAX_BATTERY_INFONUM];
            std::memset(location, 0, sizeof(location));
            std::memset(battery, 0, sizeof(battery));

            msg.get_mcdev_info(mc_status, vel_linear, vel_steer, location, battery);
            std::cout << "       mc_status=" << mc_status
                      << " vx=" << vel_linear[0]
                      << " yaw=" << vel_steer[0]
                      << " soc=" << battery[0]
                      << " voltage=" << battery[1]
                      << " current=" << battery[2]
                      << std::endl;
        }
    }

    lcm::LCM lcm_;
    std::atomic<StreamCommand> active_stream_;
};

void signalHandler(int) {
    g_running = false;
}

}  // namespace

int main() {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    TrackedLcmRequestTester tester;
    if (!tester.initialize()) {
        return 1;
    }

    tester.run();
    return 0;
}
