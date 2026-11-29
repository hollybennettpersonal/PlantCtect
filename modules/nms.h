#ifndef _SEQ_NMS
#define _SEQ_NMS

#include "nms_tools.h"
#include <stdio.h>
#include <algorithm>
#include <assert.h>
#include <iostream>
#include "../src/utilities.hpp"

/* Convenience dtype that represents the 2-tuple for a sequence */
struct Sequence{
    float score;
    std::vector<int> path;
};

std::vector<BBoxInfo> seq_nms(
    std::deque<std::vector<BBoxInfo>>& clip_boxes,
	const float nmsThresh=0.5, 
	const float linkThresh=0.3);

std::vector<BBoxInfo> diou_nms(const float nmsThresh, std::vector<BBoxInfo> binfo);

#endif