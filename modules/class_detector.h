#ifndef CLASS_DETECTOR_H_
#define CLASS_DETECTOR_H_

#include "API.h"
#include "nms_tools.h"
#include "../src/config_parser.hpp"
#include <iostream>
#include <opencv2/opencv.hpp>

struct Result
{
	int		 	id		= -1;
	float		prob	= 0.f;
	int			cam_idx;	
	cv::Rect 	rect;
};

using BatchResult = std::vector<Result>;

enum ModelType
{
	/*YOLOV2 = 0,
	YOLOV3,
	YOLOV2_TINY,
	YOLOV3_TINY,*/
	YOLOV4=0,
	YOLOV4_TINY,
	YOLOV5
};

enum Precision
{
	INT8 = 0,
	FP16,
	FP32
};

struct TRT_Config
{
	std::string file_model_cfg					= "./cfg/yolov4-tiny-3l-1c.cfg";

	std::string file_model_weights				= "./cfg/yolov4-tiny-3l-1c_best.weights";

	float detect_thresh							= 0.9;

	ModelType	net_type						= YOLOV4_TINY;

	Precision	inference_precison				= FP16;
	
	int	gpu_id									= 0;

	std::string calibration_image_list_file_txt = "./cfg/calib.txt";

};

class API Detector
{
public:
	explicit Detector();

	~Detector();

	void init(const TRT_Config &config, const Config* cfg);

	void detect(const std::vector<cv::Mat> &vec_image,
				std::vector<ClipBoxes>& clip_boxes,
				std::vector<BatchResult> &vec_batch_result);

private:
	Detector(const Detector &);
	const Detector &operator =(const Detector &);
	class Impl;
	Impl *_impl;
};

#endif // !CLASS_QH_DETECTOR_H_