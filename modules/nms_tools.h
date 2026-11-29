
#pragma once
#include <iostream>
#include <vector>
#include <deque>
#include <exception>


struct BBox{
    float x1, y1, x2, y2;
};

enum NMSType{
    NONE,
    NORMAL,
    DIOU,
    SEQ
};

struct BBoxInfo{
    BBox box;
    uint label;
    uint classId;
    float prob;
    uint frame;
};

struct ClipBoxes{
    std::deque<std::vector<BBoxInfo>> clip;
    int clip_len;
    int cur_size = 0;
    void update_clip(const std::vector<BBoxInfo>& frame_boxes)
    {
        if (clip.size() >= clip_len){
            clip.pop_back();
        }
        clip.push_front(frame_boxes);
        cur_size = clip.size();
    };
};

template<typename T>
class NMSTypeException: public std::exception
{
    private:
        T nms_type;
    public:
        NMSTypeException(T nms_type):nms_type(nms_type){}

        virtual const char* what() const throw()
        {
            return "Bad NMS type";
        }
};

typedef std::vector<std::vector<std::vector<int>>> BoxGraph;