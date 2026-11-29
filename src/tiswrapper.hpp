#ifndef TIS_WRAPPER
#define TIS_WRAPPER

#include "tiscamera/tcamcamera.h"
#include "tiscamera/tcamimage.h"
#include "config_parser.hpp"
#include <stdio.h>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <thread>
#include <chrono>
#include <string>
#include <iostream>
#include <iomanip>

//std::mutex g_print_mtx; // for making cout thread safe


// =-=-=-=-=-=-=-=-=-
void ListProperties(TcamImage &cam);
void configure_cam(TcamImage& tis_cam, const Config * config);
void shutdown_cam(TcamImage& cam);
bool acquire_image(TcamImage& tis_cam, cv::Mat& frame);
void lense_focusing(TcamImage& tis_cam);
std::vector<std::string> get_cameras(const Config * config);

#endif