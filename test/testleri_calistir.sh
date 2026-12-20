#!/bin/sh
set -e
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -I../robot_kol test_kinematik.cpp ../robot_kol/Kinematik.cpp ../robot_kol/Kayit.cpp -o /tmp/kol_test
/tmp/kol_test
./sketch_check.sh ../robot_kol
