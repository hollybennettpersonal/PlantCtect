#include "detect.hpp"
#include <mutex>
#include <ratio>
#include <thread>

/* Creates a vector from dynamically-allocated pointer */
template <typename T>
std::vector<T> ptr_to_vector(T ptr[])
{
    assert(ptr != nullptr);
    size_t n = sizeof(ptr) / sizeof(ptr[0]);
    std::vector<T> out;
    for (int i = 0; i < n; i++)
        out.push_back(ptr[i]);
    return out;
}


static bool should_spray(const DetectionBand *band, const Result res)
{
    return (band->pivot <= res.rect.y) 
        && (band->pivot >= res.rect.y + res.rect.height) 
        && (res.id == 1 || res.id == 2);
}

/* 
Creates signal and sends it.
Takes place on the main thread.
*/
void TRTDetector::send_signal()
{
    std::vector<std::vector<SpraySignal>> all_signals;
    for (int i = 0; i < batch_results.size(); i++)
    {
        all_signals.push_back(rectangles_to_signals(batch_results[i], &cams[i]));
    }
    for (auto cam_signals : all_signals)
    {
        for (auto signal : cam_signals)
        {
            send_relay(&signal);
        } 
    }
    Utilities::print_spray_signals(all_signals, batch_count);
}

/* Controls the flow of thread execution. */
void TRTDetector::control_loop()
{
    std::chrono::high_resolution_clock clk;
    opens = 0;
    batch_count = 0;
    for (int i = 0; i < cams.size(); i++)
    {
        if (cfg->is_camera_used())
        {
            cam_threads.emplace_back(&TRTDetector::camera_thread_tis, this, cams[i]);
        }
        else
        {
            cam_threads.emplace_back(&TRTDetector::camera_thread_video, this, cams[i]);
        }
    }
    // Wait for cameras to get their image
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    auto start = clk.now();
    bool any_empty = false;
    while (continue_on)
    {
        if (num_active_cams <= 0)
        {
            if (batch_count == 0)
            {
                batch_count++;
                cond.notify_all();
                continue;
            }
            else
            {
                try{
                    detect();
                }
                catch(std::runtime_error e){
                    std::cout << "Had an error in detect, probably because of an empty image. Continuing." << std::endl;
                    num_active_cams = batch_size;
                    cond.notify_all();
                }
                display_detections();
                if (batch_count % 100 == 0)
                {
                    auto end = clk.now();
                    std::chrono::duration<double> diff = end - start;
                    printf("frame %d:\topen signals %d\t\tFPS %f\n", batch_count, opens, (100.f / diff.count()));
                    start = clk.now();
                    opens = 0;
                }
                if(batch_count % RECALCULATE_PIVOT ==0){
                    det_band = {DelayEstimator::get_pivot(cfg),  0.0f };
                }
                batch_count++;
            }
        }
        
    }

    for (int i = 0; i < cam_threads.size(); i++)
    {
        if (cam_threads[i].joinable())
        {
            std::cout << "Joining thread " << i << std::endl;
            cam_threads[i].join(); // Waits for thread to finish execution
        }
    }
}

void TRTDetector::display_detections(){
    if(display || save_video){
        for (int i = 0; i < batch_results.size(); i++)
        {
            cv::Mat rgb;
            cur_frames[i].copyTo(rgb);
            BatchResult b = batch_results[i];
            for (int j = 0; j < b.size(); j++)
            {
                cv::Rect r = b[j].rect;
                cv::rectangle(rgb, cv::Point(r.x, r.y), 
                    cv::Point(r.x+r.width, r.y+r.height), 
                    CLASS_TO_COLOR[b[j].id]);
            }
            if(i == 0 && display){
                cv::imshow("Camera 0", rgb);
                cv::waitKey(1);
            }
            if(save_video){
                writers[i].write_display(rgb);
            }
        }
    }
}
    

/*
    Detection loop:
    1. Runs Inference and 
    2. sends results to be parsed/sent
*/
void TRTDetector::detect()
{
    detector.detect(cur_frames, batch_clip_boxes, batch_results);
    num_active_cams = batch_size;
    batch_count++;
    cond.notify_all();
    send_signal();
}

/*
    Primary loop:
    1. Gets video frame
    2. Updates frame vector
    3. Waits for inference to be run
*/
void TRTDetector::camera_thread_video(const Camera cam)
{
    std::cout << "started stream " << cam.idx << std::endl;
    cv::Mat frame(cfg->get_height(), cfg->get_width(), CV_8UC3);
    cv::VideoCapture frame_source(cfg->get_video_path());

    for (;;)
    {
        // Wait for detector to give green light

        frame_source.read(frame);
        if (frame.empty())
        {
            std::cout << "Empty frame. Quitting." << std::endl;
            continue_on = false;
            break;
        }
        writers[cam.idx].write_input(frame);
        // Update Frame
        --num_active_cams;
        cur_frames[cam.idx] = frame;

        std::unique_lock<std::mutex> lk(TRTDetector::mutex);
        cond.wait(lk);
    }
}

void TRTDetector::camera_thread_tis(const Camera cam){
    std::cout << "started stream " << cam.idx << std::endl;
    cv::Mat frame(cfg->get_height(), cfg->get_width(), CV_8UC3);
    TcamImage tis_cam(cfg->get_camera_order()[cam.idx]);
    configure_cam(tis_cam, cfg);
    bool success;
    for (;;)
    {
        // Wait for detector to give green light
        success = acquire_image(tis_cam, frame);
        if(!success){
            std::cout << "Missed a frame, trying again" << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            success = acquire_image(tis_cam, frame);
        }
        if (frame.empty() || !success)
        {
            std::cout << "Empty frame. Quitting." << std::endl;
            continue_on = false;
            break;
        }
        writers[cam.idx].write_input(frame);
        // Update Frame
        --num_active_cams;
        cur_frames[cam.idx] = frame;

        std::unique_lock<std::mutex> lk(TRTDetector::mutex);
        cond.wait(lk);
    }
}

bool TRTDetector::rectangles_intersect(const cv::Rect & rect1, const cv::Rect & rect2){
    cv::Rect intersect = rect1 & rect2;
    return (intersect.x != 0 || intersect.y!=0);
}

std::vector<SpraySignal> TRTDetector::rectangles_to_signals(const std::vector<Result>& cam_res, Camera *cam)
{
    const int frame_height = cfg->get_height();
    const int num_sols_in_cam = cam->sols.size();
    const int conf_interval = (int)cfg->get_conf_interval();
    // std::cout << "Det Band Pivot:" << det_band.pivot << std::endl;
    // std::cout << "conf_interval:" << conf_interval << std::endl;
    // std::cout << "frame_height:" << frame_height << std::endl;
    // std::cout << "cfg_middle:" << (int) cfg->get_middle().y << std::endl;
    const int lower_bound = (det_band.pivot - conf_interval < 0) ? 0 : det_band.pivot - conf_interval;
    const int upper_bound = (det_band.pivot + conf_interval > frame_height) ? frame_height : det_band.pivot + conf_interval;
    const int frame_width = cfg->get_width();
    const int kernel_size = upper_bound - lower_bound;
    std::vector<SpraySignal> spray_signals(num_sols_in_cam);
    std::vector<int> locations = cfg->get_solenoid_locations()[cam->idx];
    for (int i = 0; i < num_sols_in_cam; i++)
    {
        int sol_idx = cam->sols[i];
        int sol_x_min;
        if(i == 0){
            sol_x_min = 0;
        }
        else{
            sol_x_min = locations[i-1];
        }
        int sol_x_max = locations[i];
        bool intersects_with_sol = false;
        for (int r = 0; r < cam_res.size(); r++)
        {
            if( cam_res[r].prob > detection_threshold && std::count(weed_classes.begin(), weed_classes.end(),  cam_res[r].id)){
                cv::Rect res_rect = cam_res[r].rect;
                cv::Rect band = cv::Rect(cv::Point(sol_x_min, lower_bound), cv::Point(sol_x_max, upper_bound));
                intersects_with_sol = intersects_with_sol || rectangles_intersect(res_rect, band);
            }
        }
        opens += intersects_with_sol;
        Solenoid sol = sols[sol_idx];
        SpraySignal s = {
            sol.relay->idx,
            sol.idx_in_relay,
            sol.relay->socket_fd,
            intersects_with_sol,
        };
        spray_signals[i] = s;
    }
    return spray_signals;
}