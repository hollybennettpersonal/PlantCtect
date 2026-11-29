#include "class_detector.h"
#include "class_yolo_detector.hpp"

class Detector::Impl
{
public:
	Impl() {}

	~Impl(){}

	YoloDetector _detector;
};

Detector::Detector()
{
	_impl = new Impl();
}

Detector::~Detector()
{
	if (_impl)
	{
		delete _impl;
		_impl = nullptr;
	}
}

void Detector::init(const TRT_Config &config, const Config* cfg)
{
	_impl->_detector.init(config, cfg);
}

void Detector::detect(const std::vector<cv::Mat> &vec_image,
				std::vector<ClipBoxes>& clip_boxes,
				std::vector<BatchResult> &vec_batch_result)
{
	_impl->_detector.detect(vec_image, clip_boxes, vec_batch_result);
}
