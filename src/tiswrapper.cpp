#include "tiswrapper.hpp"
// List available properties helper function.
void ListProperties(TcamImage &cam)
{
    // Get a list of all supported properties and print it out
    auto properties = cam.get_camera_property_list();
    std::cout << "Properties:" << std::endl;
    for(auto &prop : properties)
    {
        std::cout << prop->to_string() << std::endl;
    }
}

void configure_cam(TcamImage& tis_cam, const Config * config){
    tis_cam.set_capture_format("BGRx", gsttcam::FrameSize{config->get_width(),config->get_height()}, gsttcam::FrameRate{30,1});
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    tis_cam.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
} 

void shutdown_cam(TcamImage& cam){
    cam.stop();
}

bool acquire_image(TcamImage& tis_cam, cv::Mat& frame){
    if( tis_cam.snapImage(90) )
    {
        // On succes do something with the image data. Here we create
        // a cv::Mat and save the image
        frame.create( tis_cam.getHeight(),tis_cam.getWidth(),CV_8UC(tis_cam.getBytesPerPixel()));
        memcpy(frame.data, tis_cam.getImageData(), tis_cam.getImageDataSize());
        cv::cvtColor(frame, frame, cv::COLOR_BGRA2BGR);
        return true;
    }
    else{
        return false;
    }
}

void lense_focusing(TcamImage& tis_cam){
    char cont = 'y';
    cv::Mat frame;
    while (cont == 'y'){
        if(tis_cam.snapImage(60) )
        {
            // On succes do something with the image data. Here we create
            // a cv::Mat and save the image
            frame.create( tis_cam.getHeight(),tis_cam.getWidth(),CV_8UC(tis_cam.getBytesPerPixel()));
            memcpy(frame.data, tis_cam.getImageData(), tis_cam.getImageDataSize());
        }
        cv::imshow("Camera 0", frame);
        cv::waitKey(0);
        std::cout << "Continue focusing? y or n";
        std::cin >> cont;
        std::cout<<"\n";
        cv::destroyAllWindows();
    }
}
std::vector<std::string> get_cameras(const Config * config){
    std::vector<std::string> serials;
    std::vector<gsttcam::CameraInfo> devices =  gsttcam::get_device_list();
    if (config->get_num_cameras() != (int)devices.size())
    {
        // Wait for 15 seconds to give cameras time to turn on
        std::this_thread::sleep_for(std::chrono::milliseconds(15000));
        std::vector<gsttcam::CameraInfo> devices =  gsttcam::get_device_list();
    }
    for(int i = 0; i < devices.size(); i++){
        serials.push_back(devices[i].serial);
    }
    // Sort cameras by left to right
    std::vector<std::string> order = config->get_camera_order();
    std::vector<std::string> serials_sorted;
    for (int i = 0; i < config->get_num_cameras(); i++)
    {
        for (int j = 0; j < config->get_num_cameras(); j++)
        {
            if (order[i].compare(serials[j]) == 0)
            {
                serials_sorted.push_back(serials[j]);
            }
        }
    }
    // Ensure that the serials were the serials expected
    assert(order.size() == serials_sorted.size());
    return serials_sorted;
}