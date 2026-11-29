#include "config_parser.hpp"
#include "network_core.hpp"
#include "constants.hpp"
#include <opencv2/core/mat.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/highgui.hpp>
#include <ostream>
#include <vector>
#include <atomic>
#include <math.h>

namespace Utilities{
    #ifndef UTILITIES_H
    #define UTILITIES_H  
    template<class T>
    void print_vector(std::vector<T> &v){
        std::cout << "[";
        for(T n : v){
            std::cout << n << ", ";
        }
        std::cout << "]" << std::endl;
    }

    class VideoWriter{
        private:
            cv::VideoWriter input_writer, mask_writer, display_writer;
            bool write_video;
            const Config* _config;
            template<typename ... Args>
            std::string string_format( const std::string& format, Args ... args )
            {
                int size_s = std::snprintf( nullptr, 0, format.c_str(), args ... ) + 1; // Extra space for '\0'
                if( size_s <= 0 ){ throw std::runtime_error( "Error during formatting." ); }
                auto size = static_cast<size_t>( size_s );
                auto buf = std::make_unique<char[]>( size );
                std::snprintf( buf.get(), size, format.c_str(), args ... );
                return std::string( buf.get(), buf.get() + size - 1 ); // We don't want the '\0' inside
            }
        public:
            VideoWriter(int cam, bool save_video, const Config* config){
                write_video = save_video;
                if(write_video){
                    auto t = std::time(nullptr);
                    auto tm = *std::localtime(&t);
                    std::ostringstream oss;
                    oss << std::put_time(&tm, "%d_%m_%Y_%H_%M_%S");
                    std::string time_string = oss.str();
                    std::cout << "TIME STRING:" << time_string <<std::endl;
                    std::string format_str = "output_videos/" + time_string + "%s_cam_%d_%s.avi";
                    if(config->is_camera_used()){
                        input_writer = cv::VideoWriter(string_format(format_str,"recorded", cam, "input"),\
                        cv::VideoWriter::fourcc('M','J','P','G'), 10 , cv::Size(config->get_width(),config->get_height()));
                    }
                    mask_writer = cv::VideoWriter(string_format(format_str, "recorded", cam, "mask"),\
                        cv::VideoWriter::fourcc('M','J','P','G'), 10 , cv::Size(config->get_width(),config->get_height()),false);
                    display_writer = cv::VideoWriter(string_format(format_str, "recorded", cam, "display"),\
                        cv::VideoWriter::fourcc('M','J','P','G'), 10 , cv::Size(config->get_width(),config->get_height()));
                }
                _config = config;
            }
            void write(cv::Mat frame, std::string destination){
                if(write_video){
                    if(destination == "input"){
                        input_writer.write(frame);
                    }
                    else if (destination == "mask")
                    {
                        mask_writer.write(frame);
                    }
                    else if(destination == "display"){
                        display_writer.write(frame);
                    }
                    else{
                        throw("Got an unexpected destination to write.");
                    }
                }
            }
            void write_mask(cv::Mat frame){
                write(frame, "mask");
            }
            void write_input(cv::Mat frame){
                if(_config->is_camera_used()){
                    write(frame, "input");
                }
            }
            void write_display(cv::Mat frame){
                write(frame, "display");
            }
    };

    void display_line(Config* config,
     std::vector<SpraySignal>& spray_signals,
      cv::Mat& masked_frame,
       int num_sols_in_cam,
        int pivot,
        VideoWriter* writer);
    #endif

    std::map<int, Solenoid> generate_solenoid_assignment(
        Config* config,
        std::vector<EthernetRelay> &relays,
        std::vector<Camera> &cams,
        std::vector<int> &socket_fds);
    void print_spray_signals(std::vector<SpraySignal> spray_signals, int frame_num);
    void print_spray_signals(std::vector<std::vector<SpraySignal>> spray_signals, int frame_num);
}