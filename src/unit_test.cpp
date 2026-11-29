#include "unit_test.hpp"


void test_cam(Config * config){
    cv::Mat frame;
    for(int i = 0; i < config->get_num_cameras(); i++){
        TcamImage tis_cam(config->get_camera_order()[i]);
        configure_cam(tis_cam, config);
        acquire_image(tis_cam, frame);
        assert(frame.channels() == config->get_channels());
        assert(frame.cols == config->get_width());
        assert(frame.rows == config->get_height());
        tis_cam.stop();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
}

void print_result(std::vector<SpraySignal> signals){
     for(int i = 0; i < signals.size(); i++){
        std::cout << signals[i].signal << " ";
    }
    std::cout << std::endl;
}

void test_rect2signal(Config * config, std::map<int, Solenoid> solenoids,
    std::vector<Camera>& cams){
    std::cout << "Making trt detector..." << std::endl;
    TRTDetector det(config, false, false, false,
                        solenoids, cams);
    std::cout << "Getting rectangles..." << std::endl;
    cv::Rect test_rectangle1 = cv::Rect(cv::Point(50,50),cv::Point(100,100));
    cv::Rect test_rectangle2 = cv::Rect(cv::Point(0,0),cv::Point(49,49));
    cv::Rect test_rectangle3 = cv::Rect(cv::Point(53,53),cv::Point(99,99));
    cv::Rect test_rectangle4 = cv::Rect(cv::Point(75,75),cv::Point(78,101));
    cv::Rect test_rectangle5 = cv::Rect(cv::Point(101,75),cv::Point(103,78));
    cv::Rect test_rectangle6 = cv::Rect(cv::Point(75,101),cv::Point(78,103));
    std::cout << "Testing rectangles..." << std::endl;
    assert(det.rectangles_intersect(test_rectangle1, test_rectangle3));
    assert(det.rectangles_intersect(test_rectangle1, test_rectangle4));
    assert(det.rectangles_intersect(test_rectangle3, test_rectangle1));
    assert(det.rectangles_intersect(test_rectangle4, test_rectangle1));
    assert(!det.rectangles_intersect(test_rectangle5, test_rectangle1));
    assert(!det.rectangles_intersect(test_rectangle1, test_rectangle2));
    assert(!det.rectangles_intersect(test_rectangle2, test_rectangle1));
    assert(!det.rectangles_intersect(test_rectangle1, test_rectangle5));
    assert(!det.rectangles_intersect(test_rectangle5, test_rectangle1));
    assert(!det.rectangles_intersect(test_rectangle1, test_rectangle6));

    std::vector<Result> cam_res;
    //Result res1 =  {
	//int		 	id		= 0;
	//float		prob	= 1;
	//int			cam_idx; 
	//cv::Rect 	rect;}
    int height = config->get_height()-1;
    int width = config->get_width()-1;
    int weed_class = config->get_weed_classes()[0];
    Result res1 = {weed_class,1,0,cv::Rect(0,0,30,30)};//top left corner
    Result res2 = {weed_class,1,0,cv::Rect(0,(int) config->get_middle().y - 15,30,30)};//middle left corner
    Result res3 = {weed_class,1,0,cv::Rect(width-30,(int) config->get_middle().y - 15,29,29)};//middle right corner
    Result res4 = {weed_class,0.01,0,cv::Rect(width-30,(int) config->get_middle().y - 15,29,29)};//middle right corner, 0.01 probability
    Result res5 = {weed_class+1,1,0,cv::Rect(width-30,(int) config->get_middle().y - 15,29,29)};//Wrong class
    Camera* cam;
    std::cout  << "USing cam" << cams[0].sols.size() << std::endl;
    cam_res = {res1};
    std::vector<SpraySignal> signals1  = det.rectangles_to_signals(cam_res, &cams[0]);
    std::cout << "Got sig1..." << std::endl;
    cam_res = {res2};
    std::vector<SpraySignal> signals2  = det.rectangles_to_signals(cam_res, &cams[0]); 
    std::cout << "Got sig2..." << std::endl;
    cam_res = {res3};
    std::vector<SpraySignal> signals3  = det.rectangles_to_signals(cam_res, &cams[0]);
    std::cout << "Got sig3..." << std::endl; 
    cam_res = {res4};
    std::vector<SpraySignal> signals4  = det.rectangles_to_signals(cam_res, &cams[0]); 
    std::cout << "Got sig4..." << std::endl;
    cam_res = {res5};
    std::vector<SpraySignal> signals5  = det.rectangles_to_signals(cam_res, &cams[0]); 
    std::cout << "Got sig5..." << std::endl;
    assert(signals1.size()==cams[0].sols.size());
    assert(signals2.size()==cams[0].sols.size());
    assert(signals3.size()==cams[0].sols.size());
    assert(signals4.size()==cams[0].sols.size());
    std::cout << "All signals the right size... (" << signals1.size() << ")" << std::endl;

    std::cout << "Signals 1: ";
    print_result(signals1);
    std::cout << "Signals 2: ";
    print_result(signals2);
    std::cout << "Signals 3: ";
    print_result(signals3);
    std::cout << "Signals 4: ";
    print_result(signals4);

    //Make sure these are all false
    for(int i = 0; i < signals1.size(); i++){
        assert(!signals1[i].signal);
        assert(!signals4[i].signal);
        assert(!signals5[i].signal);
    }
    std::cout << "Signals 1, 4,5 have no false positives..." << std::endl;
    for(int i = 1; i < signals1.size(); i++){
        assert(!signals2[i].signal);
    }
    std::cout << "Signals 2 has no false positives..." << std::endl;
    assert(signals2[0].signal);
    std::cout << "Signals 2 has no false negatives..." << std::endl;
    for(int i = 0; i < signals3.size()-1; i++){
        assert(!signals3[i].signal);
    }
     std::cout << "Signals 3 has no false negatives..." << std::endl;
    assert(signals3[signals3.size()-1].signal);
     std::cout << "Signals 3 has no false positives..." << std::endl;
}

void run_tests()
{
    Config config("./config_atv.json"); // UNCOMMENT TO TEST
    bool fallow  = false;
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
    std::cout<< "Sockets Inititalized" << std::endl;
    std::cout << "Testing solenoid assignment.." << std::endl;
    solenoids =  test_generate_solenoid_assignment(&config, relays, cams, sockets);
    std::cout << "Testing cameras.." << std::endl;
    test_cam(&config);
    std::cout << "Testing relays.." << std::endl;
    // test_relays(relays);
    std::cout << "Testingrect2signal.." << std::endl;
    std::cout << "Cam sols... " << cams[0].sols.size() << std::endl;
    test_rect2signal(&config,solenoids, cams);
}

void test_relays(std::vector<EthernetRelay> relays){
    for(int r = 0; r < relays.size(); r++){
        int socket_fd = relays[r].socket_fd;
        for(int i = 0; i < 8; i++){
            SpraySignal signal = {i, i, socket_fd, true};
            send_relay(&signal);
            send_relay(&signal);
            send_relay(&signal);
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
            signal = {i, i, socket_fd, false};
            send_relay(&signal);
            send_relay(&signal);
            send_relay(&signal);
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        }
    }
}

std::map<int, Solenoid> test_generate_solenoid_assignment(Config * config, std::vector<EthernetRelay> relays,  std::vector<Camera> & cams, std::vector<int> sockets){
    std::map<int, Solenoid> solenoids = Utilities::generate_solenoid_assignment(config, relays, cams, sockets);
    assert(solenoids.size() == config->get_num_solenoids());
    assert(cams.size() == config->get_num_cameras());
    std::map<int, std::vector<int>> cam_assignment = config->get_camera_solenoid_assignment();
    for(int i = 0; i < cams.size(); i++){
        std::cout << "expecting " << cam_assignment[i].size() << " sols for cam " << i << std::endl;
        std::cout << "found " << cams[i].sols.size() << " sols for cam " << i << std::endl;
        assert(cams[i].sols.size() == cam_assignment[i].size());
    }
    assert(relays.size() == config->get_num_relays());
    int cam_num = 0;
    int idx_in_cam = 0;
    int relay_num = 0;
    int idx_in_relay = 0;
    for(int i = 0; i < config->get_num_solenoids(); i++){
        std::cout << "Cam Num: " << cam_num << " Idx in cam " << idx_in_cam << std::endl;
        std::cout << "Relay Num: " << relay_num << " Idx in relay " << idx_in_relay << std::endl;
        Solenoid s = solenoids[i];
        std::cout << "Solenoid idx: " << i << " Idx in cam " << s.idx_in_cam << " Idx in relay " << s.idx_in_relay << std::endl;
        assert(s.cam==&cams[cam_num]);
        assert(s.idx_in_cam ==idx_in_cam);
        assert(i == config->get_camera_solenoid_assignment()[cam_num][idx_in_cam]);
        idx_in_cam++;
        if(idx_in_cam == cams[cam_num].sols.size()){
            idx_in_cam = 0;
            cam_num++;
        }
        assert(s.relay->idx==relays[relay_num].idx);
        assert(s.idx_in_relay == idx_in_relay);
        idx_in_relay++;
        if(idx_in_relay == relays[relay_num].sols.size()){
            idx_in_relay = 0;
            relay_num++;
        }
    }
    return solenoids;
}