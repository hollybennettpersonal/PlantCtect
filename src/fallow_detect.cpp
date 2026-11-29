#include "fallow_detect.hpp"

namespace Fallow{

    cv::Mat _mask(cv::Mat &frame){
        cv::Mat hsv_image(frame.size(), CV_8UC3);
        cv::Mat blue_hue_range(frame.size(), CV_8UC3);
        cv::Mat brown_hue_range(frame.size(), CV_8UC3);
        cv::Mat white_hue_range(frame.size(), CV_8UC3);
        cv::Mat composite_mask(frame.size(), CV_8UC1); // The filtered image
        cv::Mat output_mat(frame.size(), CV_8UC1);
 
        // BGR to HSV conversion
        cv::cvtColor(frame, hsv_image, cv::COLOR_BGR2HSV);
        
        // Getting hsv range
        cv::inRange(hsv_image, cv::Scalar(87, 10, 25), cv::Scalar(148, 255, 255), blue_hue_range);
        cv::inRange(hsv_image, cv::Scalar(162, 51, 89), cv::Scalar(180, 128, 255), brown_hue_range);
        cv::inRange(hsv_image, cv::Scalar(0, 0,230), cv::Scalar(180, 10,255 ), white_hue_range);
        // Combining the thresholds
        cv::addWeighted(blue_hue_range, 1.0, brown_hue_range, 1.0, 0.0, composite_mask);
        // not Bl or not Br == not(Bl and Br)
        cv::bitwise_not(composite_mask, output_mat);
        cv::bitwise_not(white_hue_range, output_mat);
        return output_mat;
    };

    /*  
    Accumulates a flattened matrix along columns
    Faster convolution O(W * (K + 1)) instead of O(W * K^2) 
    */
    std::vector<int> accumulate(std::vector<uchar> &slice, Config* config){
        int width = config->get_width();
        std::vector<int> out(width);

        for(int i = 0; i < (int) slice.size(); ++i){
            out[i % width] += slice[i];
        }
        
        return out;
    }

    /* Accumulates then runs sliding window to find max local density */
    void sliding_window(std::vector<uchar> &slice,
    std::vector<float> &local_maxima,
    int kernel_size,
    Config* config, int cam_idx){
        int width = config->get_width();

        std::vector<int> accd = accumulate(slice, config); //Flattened along columns (1xwidth)
        int partition_width = (int) width / local_maxima.capacity();
        int loc = 1;
        int sol_idx = 0;

        int max_partition_sum = 0; 
        for(int i = 0; i < kernel_size; ++i){
            max_partition_sum += accd[i];
        }
        std::vector<int> solenoid_locations = config->get_solenoid_locations()[cam_idx]; 
        int window_sum = max_partition_sum; //sum ofeverything in the slice
                
        for (int i = kernel_size; i < (int) accd.size(); i++) {
            if(loc++ == solenoid_locations[sol_idx]-1){
                local_maxima[sol_idx++] = (float) max_partition_sum / (kernel_size * kernel_size);
                max_partition_sum = 0;
            }
            window_sum = (window_sum + accd[i]) - accd[i - kernel_size];
            max_partition_sum = std::max(max_partition_sum, window_sum);
        }
        local_maxima[sol_idx] = max_partition_sum;
    }

    std::vector<SpraySignal> detect_fallow(
        cv::Mat &frame, Config* config,
        DetectionBand* band,
        std::map<int, Solenoid> &sols,
        Camera* cam, 
        bool display,
        Utilities::VideoWriter *writer)
        {
        cv::Mat masked_frame = _mask(frame);
        writer->write_mask(masked_frame);
        const int frame_height = config->get_height(); 
        const int num_sols_in_cam = cam->sols.size();
        const int conf_interval = (int) config->get_conf_interval();
        const int lower_bound = (band->pivot - conf_interval < 0) ? 0 : band->pivot - conf_interval;
        const int upper_bound = (band->pivot + conf_interval > frame_height) ? frame_height : band->pivot + conf_interval;
        const int kernel_size = upper_bound - lower_bound;
        
        std::vector<float> local_maxima(num_sols_in_cam);
        std::vector<uchar> slice(kernel_size * config->get_width());

        // Populating slice
        for(int i = lower_bound; i < upper_bound; i ++){
            for(int ii = 0; ii < config->get_width(); ii++){
                slice.push_back(masked_frame.at<uchar>(i, ii));
            }
        }

        sliding_window(slice, local_maxima, kernel_size, config, cam->idx);
        std::vector<SpraySignal> spray_signals(num_sols_in_cam);
        for(int i = 0; i < num_sols_in_cam; i++){
            int sol_idx = cam->sols[i];
            Solenoid sol = sols[sol_idx];
            SpraySignal s = {
                sol.relay->idx,
                sol.idx_in_relay,
                sol.relay->socket_fd,
                local_maxima[i] >= SPRAY_THRESHOLD,
            };
            spray_signals[i] = s;
        }
        
        if (display && cam->idx == 0){
            Utilities::display_line(config, spray_signals, masked_frame, cam->sols.size(), band->pivot, writer);
        }
        return spray_signals;
    };
};
