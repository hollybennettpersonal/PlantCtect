#include "startup.hpp"
float detect_pink_line(cv::Mat mask, Config * cfg){
    cv::Mat bottom_row; 
    mask.row(mask.rows-1).copyTo(bottom_row);
    int sum = 0;
    int non_zero = 0;
    for(int i = 0; i < bottom_row.cols; i++){
        if (bottom_row.at<uchar>(0,i) != 0){
            sum += i;
            non_zero += 1;
        }
    }
    if (non_zero>0){
        return sum / (float) non_zero;
    }
    else{
        return -1;
    }
}

cv::Mat pink_mask(cv::Mat& frame){
    cv::Mat in_range_mask;
    cv::inRange(frame, cv::Scalar(120, 20, 220), cv::Scalar(240, 160, 255), in_range_mask);
    // get the channels (dont forget they follow BGR order in OpenCV)
    std::vector<cv::Mat> channels(3);
    // split img:
    cv::split(frame, channels);   
    cv::Mat ch1 = channels[0];
    cv::Mat ch2 = channels[1];
    cv::Mat ch3 = channels[2];
    cv::Mat red_greater_blue;
    cv::compare(ch3, ch1, red_greater_blue, cv::CMP_GE);
    cv::Mat blue_greater_green;
    cv::compare(ch1, ch2, blue_greater_green, cv::CMP_GE);
    cv::bitwise_and(in_range_mask, red_greater_blue, in_range_mask);
    cv::bitwise_and(in_range_mask, blue_greater_green, in_range_mask);
    return in_range_mask;
}

void test_valve_function(std::string serial, Config* config){
    TcamImage tis_cam(serial);
    configure_cam(tis_cam, config);
    cv::Mat frame;
    cv::Mat mask;
    //cv::VideoWriter mask_writer = cv::VideoWriter("oohwacky.avi",\
    //                    cv::VideoWriter::fourcc('M','J','P','G'), 20 , cv::Size(config->get_width(),config->get_height()));
    while (true){
        acquire_image(tis_cam, frame);
        cv::Scalar v = cv::mean(frame);
        float brightness = (v[0]+v[1]+v[2])/3.0;
        frame.convertTo(frame, -1, 130/brightness, 0);
        
        mask = pink_mask(frame);
        float loc = detect_pink_line(mask, config);
        std::cout << "got location" << std::endl;
        std::cout << loc << std::endl;
        cv::imshow("Mask", mask);
        cv::imshow("Input", frame);
        //mask_writer.write(frame);
        cv::waitKey(1);
    }
}

float midpoint(int num1, int num2){
    return (num1+num2)/2;
}

void detect_valves(Config * config){
    std::cout << "Starting to detect valves" << std::endl;
    std::map<int, std::vector<int>> camera_solenoid_assignment = config->get_camera_solenoid_assignment();
    std::map<int, std::vector<int>> solenoid_locations; // maps cammera to end of solenoid region (exclusive) (eg, camera 1 solenoid 2's region ends at 350)
    int location;
    int last_location;
    cv::Mat frame;
    cv::Mat mask;
    for(int c = 0; c < config-> get_num_cameras(); c++){
        std::cout << "Setting up camera " << c << std::endl;
        TcamImage tis_cam(config->get_camera_order()[c]);
        configure_cam(tis_cam, config);
        //test_valve_function(&frame_source, config);
        solenoid_locations.insert(std::pair<int,std::vector<int>>(c,{}) );
        for(int s = 0; s < camera_solenoid_assignment[c].size(); s++){
            location = -1;
            while(location == -1){
                std::cout << "Please put indicator in front of solenoid " << camera_solenoid_assignment[c][s] << "then press enter";
                std::cin.get();
                acquire_image(tis_cam, frame);
                cv::Scalar v = cv::mean(frame);
                float brightness = (v[0]+v[1]+v[2])/3.0;
                frame.convertTo(frame, -1, 130/brightness, 0);
                mask = pink_mask(frame);
                location = (int) detect_pink_line(mask, config);
            }
            if (s==0){
                continue;
            }
            solenoid_locations[c].push_back(midpoint(last_location, location));
            last_location = location;
            if(s == camera_solenoid_assignment[c].size()-1){
                solenoid_locations[c].push_back(config->get_width());
            }
            
        }
        std::sort(solenoid_locations[c].begin(),solenoid_locations[c].end());
    }
    config->set_solenoid_locations(solenoid_locations);
    config->write_config();
}