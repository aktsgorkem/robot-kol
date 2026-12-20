#!/bin/sh
set -e
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -I../robot_arm test_kinematics.cpp ../robot_arm/Kinematics.cpp ../robot_arm/Recording.cpp -o /tmp/arm_test
/tmp/arm_test
./sketch_check.sh ../robot_arm
