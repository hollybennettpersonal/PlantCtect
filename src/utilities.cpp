#include "utilities.hpp"


namespace Utilities{

    void display_line(Config *config,
     std::vector<SpraySignal> &spray_signals,
      cv::Mat &masked_frame,
       int num_sols_in_cam,
        int pivot,
        VideoWriter *writer){
        cv::Mat rgb;
        cv::cvtColor(masked_frame, rgb, cv::COLOR_GRAY2RGB);
        //const int line_width = (int) config->get_width() / num_sols_in_cam;
        //int line_start_pos = 0;
        //int line_end_pos = line_width;
        std::vector<int> cam_end_locations = config->get_solenoid_locations()[0];
        for(int i = 0; i < cam_end_locations.size(); i++){
            int line_start_pos;
            if(i==0){
                line_start_pos = 0;
            }
            else{
                line_start_pos = cam_end_locations[i-1];
            }
            int line_end_pos = cam_end_locations[i];
            cv::line(rgb, cv::Point2i(line_start_pos, pivot),
                        cv::Point2i(line_end_pos, pivot),
                        spray_signals[i].signal ? cv::Scalar(0, 0, 255) : cv::Scalar(255, 0, 0) 
                        , 10, cv::LINE_4);
        }
        cv::imshow("Camera 0", rgb);
        writer->write_display(rgb);
        cv::waitKey(1);
    }
    
    /*  
        Assigns solenoids to cameras and ethernet relays. Creates a mapping from index to Solenoid.
        Also generates a vector of relays and cameras with their assignments.
     */
    std::map<int, Solenoid> generate_solenoid_assignment(Config* config,
     std::vector<EthernetRelay> &relays,
      std::vector<Camera> &cams,
        std::vector<int> &socket_fds){
        int num_solenoids = config->get_num_solenoids();
        int num_cameras = config->get_num_cameras();
        int r = (num_solenoids % num_cameras);
        int q = num_solenoids / num_cameras;
        int ii = 0;
        int relay_idx = 0;
        std::map<int, Solenoid> solenoids;
        EthernetRelay e = {relay_idx, socket_fds[0], std::vector<int>(8)};
        
        // Generating solenoids
        int idx = 0;
        for(int i = 0; i < num_cameras; i++){
            // Camera heights will need to be callibrated
            Camera cam = (Camera) {i, config->get_height_from_gnd(), std::vector<int>()};
            cam.sols = config->get_camera_solenoid_assignment()[i];
            cams[i] = cam;
            for(int idx_in_cam = 0; idx_in_cam < cam.sols.size(); idx_in_cam++){
                int idx_in_relay = idx % 8;
                if(idx_in_relay == 0 && idx != 0){
                    relays[relay_idx] = e;
                    e = {++relay_idx, socket_fds[relay_idx], std::vector<int>(8)};
                    e.sols[idx_in_relay] = idx;
                }
                Solenoid s = {&relays[relay_idx], idx_in_relay, &cams[i], idx_in_cam};
                e.sols[idx_in_relay] = idx;
                solenoids.insert(std::pair<int, Solenoid>(idx, s));
                idx++;
            }
        }
        relays[relay_idx] = e; // in case it didn't get added
        return solenoids;
    }
    void print_spray_signals(std::vector<SpraySignal> spray_signals, int frame_num){
        std::cout << "Frame " << frame_num << ": ";
        for(int i = 0; i < spray_signals.size(); i++){
            std::cout << (int) spray_signals[i].signal << " ";
        }
        std::cout << std::endl;
    }
    void print_spray_signals(std::vector<std::vector<SpraySignal>> spray_signals, int frame_num){
        std::cout << "Frame " << frame_num << ": ";
        for(int i = 0; i < spray_signals.size(); i++){
            for(int j = 0; j < spray_signals[i].size(); j++){
                std::cout << (int) spray_signals[i][j].signal << " ";
            }
            
        }
        std::cout << std::endl;
    }  
};