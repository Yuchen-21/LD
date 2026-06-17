# LCM-Only Build and Run

This project now runs without ROS. It receives CAN feedback and serves LCM query
responses for `REQ_QUERY_STATE_MC`.

## Build

```bash
cd /home/yyc_orin/extend/YYC/LD/LD_new_1230_v1/src/can_test
mkdir -p build
cd build

cmake .. \
  -DCMAKE_BUILD_TYPE=Release \
  -DZY_INTERFACE_ROOT=/home/yyc_orin/YYC/nezha_XXXXX/interface/zy_interface_lib

make -j
```

## Run

1) Configure CAN (example for `can0` at 500kbps):

```bash
sudo ip link set can0 type can bitrate 500000
sudo ip link set up can0
```

2) Start the LCM node:

```bash
./tracked_lcm_node
# or specify CAN interface:
./tracked_lcm_node can1
```

Optional: the keyboard control demo is still available:

```bash
./tracked_vehicle_control
```

## Modify Behavior

Common changes live in:

- LCM URL / device identity / response meta:
  `can_test/src/tracked_lcm_node.cpp`
  - `lcm_intf.Init(...)`
  - `UniProtoMsgHead resp_head(...)`
  - `UniProtoMsgTail resp_tail(...)`

- CAN feedback to LCM mapping:
  `can_test/src/tracked_lcm_node.cpp`
  - `fillLcmArrays(...)`
  - `getMcStatus(...)`

- CAN IDs / timeouts / scaling:
  `can_test/include/SystemConfig.h`
  `can_test/src/ProtocolParser.cpp`

If you add new fields to the LCM response, extend the arrays in
`fillLcmArrays(...)` and update the mapping accordingly.
