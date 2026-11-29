#include "delay_estimation.hpp"
#include "fallow_detect.hpp"
#include "config_parser.hpp"
#include "network_core.hpp"
#include "detect.hpp"
#include "gps_interface.hpp"
#include "startup.hpp"
#include "unit_test.hpp"
#include "tiswrapper.hpp"
#include <mutex>
#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>
#include <condition_variable>
#include <cstdio>
#include <string>
#include <chrono>
#include <map>
#include <fstream>
#include <iostream>
#include <ctime>
#include <thread>

bool open_valves = false;
bool close_valves = false;
bool fallow = false;
bool display = false;
bool save_video = false;
bool focus_lenses = false;
bool log_output = false;
bool installation = false;
bool run_unit_tests = false;
std::ofstream file;
std::string stdout_log = "Logs/";
std::streambuf *coutbuffer;



void print_help(){
    printf("=====[ Help ]=====\n");
    printf("./Inference -[d, h, t, s, r, o, c]\n");
    printf(
       "Possible Flags: \
        \n-d => Display results \
        \n-h => Display help \
        \n-t => Run without sending solonoid signal (dry-run) \
        \n-s => Save Video \
        \n-r => Log Output \
        \n-o => Open valves \
        \n-c => Close valves\n");
    printf("==================\n");
        
}

void parse_flags(int argc, char** argv){
    for (int i = 1; i < argc; i++) { 
        std::string argv_string = std::string(argv[i]);
        if (argv_string.front() == '-'){
            char flag = argv_string.at(1);
            switch(flag){
                case 'i':
                    installation = true;
                    break;
                case 'd':
                    display = true;
                    break;
                case 's':
                    save_video = true;
                    break;
                case 'l':
                    focus_lenses = true;
                    break;
                case 'u':
                    run_unit_tests = true;
                    break;
                case 'r':
                    {
                        log_output = true;
                        time_t now = time(0);
                        char* currentTime = ctime(&now);
                        stdout_log.append(currentTime);
                        file.open(stdout_log);
                        auto cout_buf = std::cout.rdbuf(file.rdbuf());
                    }
                    break;
                case 'o':
                    open_valves = true;
                    break;
                case 'c':
                    close_valves = true;
                    break;
                default:
                    print_help();
                    break;
            }
        }
        else{
            print_help();
        }
    }
    std::cout << 
                "==================\n" <<
                "Installation Mode: " << installation <<  "\n" <<
                "Display Mode: " << display << "\n" <<
                "Video Saving: " << save_video << "\n" <<
                "Focus Lenses: " << focus_lenses << "\n" <<
                "Run Unit Tests: " << run_unit_tests << "\n" 
                "Opening Valves: " << open_valves << "\n"
                "Closing Valves: " << close_valves << "\n"
                "==================" << std::endl;
}

/*
    Run fallow camera thread. Inputs information from the camera descirbed by device_info, which is turned into an
    Arena::Idevice as passing devices between threads can cause problems. Psystem is used to create the device. 
*/
static void fallow_camera_thread(Config* config, std::map<int, Solenoid> sols, Camera cam, bool display){
    std::cout << "started stream" << cam.idx << std::endl;
    Utilities::VideoWriter writer(cam.idx, save_video, config);
    cv::Mat frame(config->get_height(), config->get_width(), CV_8UC3);
    DetectionBand band = {(int) config->get_height()/2, 0.0f};
    // Camera_ frame_source;
    //TisCamera frame_source(config->get_camera_order()[cam.idx], config);
    TcamImage tis_cam(config->get_camera_order()[cam.idx]);
    std::cout << "serial nm" << config->get_camera_order()[cam.idx] <<std::endl;
    configure_cam(tis_cam, config);
    std::cout << "Created and configured cams" << std::endl;
    if(focus_lenses){
        lense_focusing(tis_cam);
    }

    int count = 0;
    int opens = 0;
    std::chrono::high_resolution_clock clk;
    auto start = clk.now();
    int timeouts = 0; //if have 3 timeouts pass 3, restart device 
    bool success = true;
    for(;;){
        success = acquire_image(tis_cam, frame);
        if(!success){
            std::cout << "Skipped an mage!" << std::endl;
            continue;
        }
        if (frame.empty()){
            std::cout << "Error getting frame" << "\n";
            break;
        }
        // band = Est.make_detection_band(old_gray, frame_gray, count, band);
        writer.write_input(frame);
        band = (DetectionBand) {DelayEstimator::get_pivot(config), 0.f};
                
        std::vector<SpraySignal> signals = Fallow::detect_fallow(frame, config, &band, sols, &cam, display, &writer);
        for(auto sig : signals){
            send_relay(&sig);
            if(sig.signal) opens++;
        }
        count++;
        // Keep until ready to push to production
        if(count % 100 == 0) {
            auto end = clk.now();
            std::chrono::duration<double> diff = end - start;
            printf("thread %d:\tframe %d\topen signals %d\tFPS %f\n", cam.idx, count, opens, (100.f/diff.count()));
            start = clk.now();
            opens = 0;
        }
        // old_gray = frame_gray.clone();
    }
    //pSystem->DestroyDevice(device);
}


int main(int argc, char** argv){
    parse_flags(argc, argv);
    int no_flags = 1;
    char** no_flag_char = argv;
    gst_init(&no_flags, &no_flag_char);
    std::string config_file_path = "./config_atv.json";
    Config config(config_file_path); 
    if(run_unit_tests){
        std::cout << "Running the unit tests..." << "\n";
        run_tests();
        return 0;
    }
    fallow  = config.get_fallow();
    std::cout << "Running fallow? " << fallow << std::endl; 
    std::vector<int> sockets(config.get_num_relays());
    std::map<int, Solenoid> solenoids;
    //std::vector<Arena::IDevice *> devices;
    std::vector<Camera> cams(config.get_num_cameras());
    
    config.display_config();
    	
    std::vector<EthernetRelay> relays(config.get_num_relays());

    for(int i = 0; i < config.get_num_relays(); i++){
        int _sock = init_socket(IP_MAP.at(i), UDP_PORT);
        sockets[i] = _sock;
    }
    std::cout<< "Sockets Inititalized" << "\n";
    //pSystem->UpdateDevices(100);
    //device_infos = getCameras(pSystem, &config);
    
    // Running installation protocol
    //if(installation){
    //    detect_valves(device_infos, pSystem, &config);
    //}

    solenoids = Utilities::generate_solenoid_assignment(&config, relays, cams, sockets);
    std::cout << "Finished assigning solenoids and creating structs" << "\n";
    
    if (open_valves || close_valves){
        for (Camera cam : cams){
            // closing valves takes presedence over opening them.
            (close_valves ? close_valves_in_cam : open_valves_in_cam) (solenoids, &cam);
        }

        return 0;
    }
    
    std::vector<std::thread> threads;
    GPS::spawn_thread();

    if (fallow){
        for(int i = 0; i < config.get_num_cameras(); i++){
            if(config.is_camera_used()){
                threads.emplace_back(fallow_camera_thread, &config, solenoids, cams[i], display);  
            }else{
                threads.emplace_back(fallow_camera_thread, &config, solenoids, cams[i], display); 
            }
        }
        for(int i = 0; i < config.get_num_cameras(); i++){
            if (threads[i].joinable())
            {
                std::cout << "Joining thread " << i << "\n";
                threads[i].join();  // Waits for thread to finish execution
            }
        }
        //deactivateSystem(devices, pSystem);
    }else{
        TRTDetector det(&config, focus_lenses, save_video, display,
                        solenoids, cams);  
        det.control_loop();
    }
}
