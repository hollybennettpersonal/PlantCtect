#include "delay_estimation.hpp"
#include "fallow_detect.hpp"
#include "config_parser.hpp"
#include "network_core.hpp"
#include "detect.hpp"
#include "gps_interface.hpp"
#include "startup.hpp"
#include "class_detector.h"
#include <string>
#include <chrono>
#include <assert.h>
#include "utilities.hpp"

#ifndef UNIT_TESTS
#define UNIT_TESTS

//NETWORK CORE UNIT TESTS
std::map<int, Solenoid> test_generate_solenoid_assignment(Config * config, std::vector<EthernetRelay> relays,  std::vector<Camera> & cams, std::vector<int> sockets);

/* One by one, send an open then close signal to each relay. Good for checking wiring. */
void test_relays(std::vector<EthernetRelay> relays);

void test_cam(Config * config);

void print_result(std::vector<SpraySignal> signals);

void test_gps();

void test_rect2signal(Config * config, std::map<int, Solenoid> solenoids,
    std::vector<Camera>& cams);

void test_delay_estimation();

void run_tests();
#endif