#include <opencv2/core/types.hpp>
#include <opencv2/opencv.hpp>
#include "network_core.hpp"
#include "constants.hpp"
#include "config_parser.hpp"
#include "gps_interface.hpp"
#include <opencv2/optflow.hpp>
#include <math.h>
#include <numeric>
#include <unordered_map>
#include <serial/serial.h>
#include <serial/v8stdint.h>
#include <nmeaparse/nmea.h>
#include <nmeaparse/NMEACommand.h>
#include <nmeaparse/NMEAParser.h>


#ifndef DELAY_EST_H
    #define DELAY_EST_H

    enum SprayType{
        WATER,
        GLYPHOSPHATE,
        // more to come
    };

    const std::unordered_map<SprayType, int> DensityOf = {
        {WATER, 997},
        {GLYPHOSPHATE, 1700},
        // more to come
    };

    struct DetectionBand{
        int pivot;
        double slope;
    };

    class DelayEstimator{
        private:
            std::vector<cv::Point2f> start_pts;
            std::vector<cv::Point2f> prev_pts;
            std::vector<cv::Point2f> next_pts;

            float _calc_theta(const Config* config);
            void _reset_points();
        public:
            std::vector<cv::Point2f> get_pt0(){ return prev_pts; }
            std::vector<cv::Point2f> get_pt1(){ return next_pts; }

            DelayEstimator(cv::Mat &frame){
                start_pts.reserve(NUM_TRACKS);
                next_pts.reserve(NUM_TRACKS);
                prev_pts.reserve(NUM_TRACKS);
                cv::goodFeaturesToTrack(frame, start_pts, NUM_TRACKS, 0.3, DIST_BTW_TRACKS);
                _reset_points();
            }

            static int get_pivot(const Config* config){
                float est_frame_dist = config->get_height_from_gnd() * std::tan(config->get_vertical_fov());
                float fps = GPS::get_latest_speed();
                float est_dist_traveled_delay = fps * config->get_droplet_delay();

                int pos = (int) config->get_height() * (1 - (est_dist_traveled_delay/est_frame_dist));
                int ret = pos >= 0 ? (pos < config->get_height() ? pos : config->get_height()) : 0;
                return ret;
            }
            DetectionBand make_detection_band(cv::Mat &prev_gray, cv::Mat &cur_gray, int frame_count, DetectionBand &prev_bandl, Config* config);
    };
#endif


