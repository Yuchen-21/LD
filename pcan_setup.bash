#!/bin/sh
sudo rmmod pcan
sudo modprobe can
sudo modprobe can_raw
sudo modprobe pcan
sudo ip link set down can0
sudo ip link set can0 type can bitrate 500000
sudo ip link set up can0
sudo ifconfig can0 txqueuelen 1000
