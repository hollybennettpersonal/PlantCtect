#ifndef TRT_INFER
#define TRT_INFER
#define RECALCULATE_PIVOT 5

#include "yolo.h"
#include "trt_utils.h"
#include "constants.hpp"
#include "utilities.hpp"
#include "network_core.hpp"
#include "fallow_detect.hpp"
#include "class_detector.h"
#include "config_parser.hpp"
#include "class_yolo_detector.hpp"
#include "tiswrapper.hpp"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include <thread>
#include <future>
#include <condition_variable>
#include "NvInfer.h"
#include <opencv2/opencv.hpp>


class TRTDetector{
  public:
    TRTDetector(
      const Config* config,
      bool focus, 
      bool save,
      bool disp,
      std::map<int, Solenoid>& s, 
      std::vector<Camera>& c
    )
    {
      display = disp;
      focus_lenses = focus;
      save_video = save;
      cfg = config;
      sols = s;
      cams = c;
      // m_InferParams
      config_v4_tiny = {                        // Model config
        cfg->get_trt_cfg_path(),
        cfg->get_weights_path(),
        0.7,                                    // detection thresh
        YOLOV4_TINY,                            // model type
        static_cast<Precision>(cfg->get_precision()),
        0,                                      // gpu-id
        cfg->get_int8_calib_path(),             // calibration images
      };
      if(cfg->is_camera_used()){
        serials =  get_cameras(config);
      }
      
      batch_size = config->get_num_cameras();

      for(int i = 0; i < batch_size; ++i){
        ClipBoxes c;
        c.clip_len = clip_len;
        batch_clip_boxes.push_back(c);
      }

      batch_size = cfg->get_num_cameras();
      num_active_cams = batch_size;
      continue_on = true;
      det_band = {(int) cfg->get_middle().y, 0.0f};
      cur_frames.resize(batch_size);
      detector.init(config_v4_tiny, cfg);
      std::cout << "Making the video writers. If you get a gstreamer error, make sure the output_videos directory exists" << std::endl;
      for(int i = 0; i < batch_size; i++){
        writers.push_back(Utilities::VideoWriter(i, save_video, cfg));
      }
      detection_threshold = config->get_nmsThresh();
      weed_classes = cfg->get_weed_classes();
    }
    void stop_inference();
    int get_active_cams() { return num_active_cams; }
    std::vector<SpraySignal> rectangles_to_signals(const std::vector<Result>& cam_res, Camera* cam);
    bool rectangles_intersect(const cv::Rect & rect1, const cv::Rect & rect2);
    void control_loop();
  
  private:
    const Config* cfg;
    int batch_size, batch_count, opens;
    bool focus_lenses, save_video, display;
    std::vector<Utilities::VideoWriter> writers;
    std::vector<Camera> cams;
    std::vector<std::thread> cam_threads;
    std::vector<int> weed_classes;
    // sequence NMS stuff
    int clip_len = 15;
    std::vector<ClipBoxes> batch_clip_boxes;

    std::vector<cv::Mat> cur_frames;
    std::vector<TensorInfo> output_tensors;
    std::vector<std::vector<Result>> batch_results;
    std::vector<std::string> serials;
    float detection_threshold;

    float MIN_PROBABILITY;
    std::map<int, Solenoid> sols;
    std::atomic_int num_active_cams;
    bool continue_on;
    std::condition_variable cond;
    std::mutex mutex;

    DetectionBand det_band;
    YoloDetector detector;
  	TRT_Config config_v4_tiny;
    const std::vector<cv::Scalar> CLASS_TO_COLOR = {
      cv::Scalar(0,255,0),
      cv::Scalar(0,0,255),
      cv::Scalar(255,0,0)
    };
    void detect();
    void send_signal();
    void _parse_outputs();                      // Not implemented
    void display_detections();
    void camera_thread_video(const Camera cam);
    void camera_thread_tis(const Camera cam);
};

#endif