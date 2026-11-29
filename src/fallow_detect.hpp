#include "delay_estimation.hpp"
#include "constants.hpp"
#include "utilities.hpp"
#include "network_core.hpp"
#include <atomic>
#include <opencv2/opencv.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <vector>
#include <math.h>

// #include <opencv4/opencv2/imgproc.hpp>
// #include <opencv4/opencv2/highgui.hpp>

namespace Fallow{ 
    std::vector<SpraySignal> detect_fallow(cv::Mat &frame, Config* config, DetectionBand* band, std::map<int, Solenoid> &sols, Camera* cam, bool display, Utilities::VideoWriter *writer);
    std::vector<SpraySignal> rectangles_to_signals(std::vector<cv::Rect> detections, Config* config, DetectionBand* band, 
        std::map<int, Solenoid> &sols, Camera* cam, bool display,  Utilities::VideoWriter *writer);
};


