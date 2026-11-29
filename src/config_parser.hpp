#include "constants.hpp"
#include "../modules/nms_tools.h"
#include <experimental/filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <opencv2/opencv.hpp>
#include <stdio.h>

#ifndef CONFIG_H
#define CONFIG_H

class Config {
  private:
    int height, width, num_solenoids, num_cameras, num_relays, frame_rate,
        droplet_diam, channels, precision;
    int nmsType = 1;
    float height_from_gnd, droplet_delay, conf_interval, vertical_fov, nmsThresh;
    bool use_camera, fallow;
    std::string config_path, video_path, engine_path, trt_cfg_path, weights_path, int8_calib_path;
    std::map<int, std::vector<int>> camera_solenoid_assignment, solenoid_locations;
    cv::Point2f middle;
    std::vector<int> weed_classes;
    nlohmann::json config_json;
    std::vector<std::string> camera_order;
  public:
    Config(std::string cfg_path) {
      config_path = cfg_path;
      std::printf("Using configuration from: %s\n", cfg_path.c_str());
      std::ifstream stream(cfg_path);
      assert(!stream.bad());
      std::string cfg_string = std::string((std::istreambuf_iterator<char>(stream)),
                                std::istreambuf_iterator<char>());
      assert(!cfg_string.empty());

      // IMPORTANT -> !!Maintain Pascal Case!!
      config_json = nlohmann::json::parse(cfg_string);
      width = config_json["FrameWidth"];
      channels = config_json["Channels"];
      height = config_json["FrameHeight"];
      frame_rate = config_json["FrameRate"];
      use_camera = config_json["UseCamera"];
      video_path = config_json["VideoPath"];
      engine_path = config_json["EnginePath"];
      num_cameras = config_json["NumOfCameras"];
      droplet_diam = config_json["DropletDiam"];
      vertical_fov = config_json["VerticalFOV"];
      num_relays = config_json["NumOfEthRelays"];
      num_solenoids = config_json["NumOfSolenoids"];
      height_from_gnd = config_json["HeightFromGND"];
      trt_cfg_path = config_json["ConfigPath"];
      weights_path = config_json["WeightsPath"];
      nmsThresh = config_json["NMSThresh"];
      nmsType = config_json["NMSType"];
      int8_calib_path = config_json["Int8CalibrationPath"];
      precision = config_json["Precision"];
      fallow = config_json["Fallow"];
      weed_classes = config_json.at("WeedClasses").get<std::vector<int>>();
      camera_order = config_json.at("CameraOrder").get<std::vector<std::string>>();
      camera_solenoid_assignment = config_json.at("CameraSolenoidAssignment").get<std::map<int, std::vector<int>>>();
      solenoid_locations = config_json.at("SolenoidLocations").get<std::map<int, std::vector<int>>>();
      // IMPORTANT -> !!Maintain Pascal Case!!

      middle = {(float)height / 2, (float)width / 2};
      droplet_delay =
          height_from_gnd /
          (((30000000 * (TO_MICRON(droplet_diam) * TO_MICRON(droplet_diam)))) -
          (0.75 / (((0.75 + height_from_gnd) * (0.75 + height_from_gnd) *
                    (0.75 + height_from_gnd)))));
      conf_interval = width * MARGIN_OF_ERROR;
    }
    void write_config(){
      std::ofstream out(config_path);
      out << config_json.dump();
      out.close();
    }
    int get_height() const { return height; }
    int get_width() const { return width; }
    int get_num_solenoids() const { return num_solenoids; }
    int get_num_cameras() const { return num_cameras; }
    int get_num_relays() const { return num_relays; }
    int get_frame_rate() const { return frame_rate; }
    int get_droplet_diam() const { return droplet_diam; }
    int get_channels() const { return channels; }
    int get_precision() const { return precision; }
    bool is_camera_used() const { return use_camera; }
    bool get_fallow() const { return fallow; }
    float get_vertical_fov() const { return vertical_fov; }
    float get_height_from_gnd() const { return height_from_gnd; }
    float get_droplet_delay() const { return droplet_delay; }
    float get_conf_interval() const { return conf_interval; }
    float get_nmsThresh() const { return nmsThresh; }
    NMSType get_nmsType() const { return static_cast<NMSType>(nmsType); }
    cv::Point2f get_middle() const { return middle; };
    std::string get_video_path() const { return video_path; }
    std::string get_engine_path() const { return engine_path; }
    std::vector<std::string> get_camera_order() const { return camera_order;}
    std::map<int, std::vector<int>> get_camera_solenoid_assignment() const {return camera_solenoid_assignment;}
    std::map<int, std::vector<int>> get_solenoid_locations() const {return solenoid_locations;}
    void set_solenoid_locations(std::map<int, std::vector<int>> locations) {
      solenoid_locations = locations; 
      config_json["solenoid_locations"] = locations;}
    std::string get_trt_cfg_path() const { return trt_cfg_path; }
    std::string get_weights_path() const { return weights_path; }
    std::string get_int8_calib_path() const { return int8_calib_path; }
    std::vector<int> get_weed_classes() const { return weed_classes;}
    void display_config(){
      std::cout << "Height: " << get_height() << "\n";
      std::cout << "Width: " << get_width() << "\n";
      std::cout << "Num Solenoids: " << get_num_solenoids() << "\n";
      std::cout << "Num Cameras: " << get_num_cameras() << "\n";
      std::cout << "Num Relays: " << get_num_relays() << "\n";
      std::cout << "Frame Rate: " << get_frame_rate() << "\n";
      std::cout << "Droplet Diameter: " << get_droplet_diam() << "\n";
      std::cout << "Channels: " << get_channels() << "\n";
      std::cout << "Camera Used?: " << is_camera_used() << "\n";
      std::cout << "Vertical FOV: " << get_vertical_fov() << "\n";
      std::cout << "Height From gnd: " << get_height_from_gnd() << "\n";
      std::cout << "Droplet Delay: " << get_droplet_delay() << "\n";
      std::cout << "Conf. Interval: " << get_conf_interval() << "\n";
      std::cout << "NMS Type: " << get_nmsType() << "\n";
      std::cout << "Middle: " << get_middle() << "\n";
      std::cout << "Video Path: " << get_video_path() << "\n";
      std::cout << "Engine Path: " << get_engine_path() << "\n";
      std::cout << "Config Path: " << get_trt_cfg_path() << "\n";
      std::cout << "Weights Path: " << get_weights_path() << "\n";
      std::cout << "Int8 Calibration Path: " << get_int8_calib_path() << std::endl;
    }
    
};
#endif