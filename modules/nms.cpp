#include "nms.h"
#include "nms_tools.h"

//==================================//
//		Utility Functions			//
//==================================//

template<typename T>
std::vector<T> compute_areas(const std::vector<BBoxInfo>& boxes){
	unsigned int N = boxes.size();
	std::vector<T> areas;
	for (int i = 0; i < N; i++){
		areas.push_back((boxes[i].box.x2 - boxes[i].box.x1) *
						 (boxes[i].box.y2 - boxes[i].box.y1));
	}
	return areas;
}

template<typename T>
int argmax(const std::vector<T>& lst){
	int max_idx = 0;
	int max_val = -1;
	for (int i = 0; i < lst.size(); i++){
		if (lst[i] > max_val){
			max_val = lst[i];
			max_idx = i; 
		}
	}
	return max_idx;
}

/* Convenience function to check for empty score index */
void add_score_so_far(
	const std::vector<std::vector<float>>& scores,
	std::vector<Sequence>& i_max_path,
	const std::vector<int>& path_so_far,
	float score_so_far, int frame_idx, int box_idx
	){
	if (scores[frame_idx].empty()){
		i_max_path.push_back({
		score_so_far,
		path_so_far});
	}else{
		i_max_path.push_back({
		scores[frame_idx][box_idx] + score_so_far,
		path_so_far});
	}
}

std::vector<std::vector<float>> compute_overlap(
	const std::vector<BBoxInfo>& boxes,
	const std::vector<BBoxInfo>& queries,
	const std::vector<float>& areas
){
	unsigned int N = boxes.size();
    unsigned int K = queries.size();

    std::vector<std::vector<float>> overlaps(N, std::vector<float>(K));
    double iw, ih, box_area, ua;
    int k, n;

	for (k = 0; k < K; k++){
		box_area = areas[k];
		for (n = 0; n < N; n++){
			iw = std::min(boxes[n].box.x2, queries[k].box.x2) - 
				 std::max(boxes[n].box.x1, queries[k].box.x1);
			if (iw <= 0) continue;

			ih = std::min(boxes[n].box.y2, queries[k].box.y2) - 
				 std::max(boxes[n].box.y1, queries[k].box.y1);
			if (ih <= 0) continue;

			ua = ((boxes[n].box.x2 - boxes[n].box.x1) *
				  (boxes[n].box.y2 - boxes[n].box.y1)) + 
				  box_area - (iw * ih);
			overlaps[n][k] = (iw * ih) / ua;
		}
	}
	return overlaps;
}

/* Takes a 2d std::vector of BBoxInfo structs and reurns their scores */
std::vector<std::vector<float>> bbinfo_to_scores(const std::deque<std::vector<BBoxInfo>>& bbinfo){
	std::vector<std::vector<float>> out;
	for(int i = 0; i < bbinfo.size(); i++){
		std::vector<float> row;
		for(int ii = 0; ii < bbinfo[i].size(); ii++){
			row.push_back(bbinfo[i][ii].prob);
		}
		out.push_back(row);
	}
	return out;
}

//==================================//
//			Other NMS Forms			//
//==================================//

std::vector<BBoxInfo> diou_nms(const float nmsThresh, std::vector<BBoxInfo> binfo)
{
	auto overlap1D = [](float x1min, float x1max, float x2min, float x2max) -> float
	{
		if (x1min > x2min)
		{
			std::swap(x1min, x2min);
			std::swap(x1max, x2max);
		}
		return x1max < x2min ? 0 : std::min(x1max, x2max) - x2min;
	};
	auto computeIoU = [&overlap1D](BBox& bbox1, BBox& bbox2) -> float
	{
		float overlapX = overlap1D(bbox1.x1, bbox1.x2, bbox2.x1, bbox2.x2);
		float overlapY = overlap1D(bbox1.y1, bbox1.y2, bbox2.y1, bbox2.y2);
		float area1 = (bbox1.x2 - bbox1.x1) * (bbox1.y2 - bbox1.y1);
		float area2 = (bbox2.x2 - bbox2.x1) * (bbox2.y2 - bbox2.y1);
		float overlap2D = overlapX * overlapY;
		float u = area1 + area2 - overlap2D;
		return u == 0 ? 0 : overlap2D / u;
	};

	//https://arxiv.org/pdf/1911.08287.pdf
	auto R = [](BBox &bbox1,BBox &bbox2) ->float
	{
		float center1_x = (bbox1.x1 + bbox1.x2) / 2.f;
		float center1_y = (bbox1.y1 + bbox1.y2) / 2.f;
		float center2_x = (bbox2.x1 + bbox2.x2) / 2.f;
		float center2_y = (bbox2.y1 + bbox2.y2) / 2.f;

		float d_center = (center1_x - center2_x)* (center1_x - center2_x) 
						+ (center1_y - center2_y)*(center1_y - center2_y);
		//smallest_enclosing box
		float box_x1 = std::min({ bbox1.x1, bbox1.x2, bbox2.x1, bbox2.x2 });
		float box_y1 = std::min({ bbox1.y1, bbox1.y2, bbox2.y1, bbox2.y2 });
		float box_x2 = std::max({ bbox1.x1, bbox1.x2, bbox2.x1, bbox2.x2 });
		float box_y2 = std::max({ bbox1.y1, bbox1.y2, bbox2.y1, bbox2.y2 });

		float d_diagonal = (box_x1 - box_x2) * (box_x1 - box_x2) +
						   (box_y1 - box_y2) * (box_y1 - box_y2);

		return d_center / d_diagonal;
	};
	std::stable_sort(binfo.begin(), binfo.end(),
		[](const BBoxInfo& b1, const BBoxInfo& b2) { return b1.prob > b2.prob; });
	std::vector<BBoxInfo> out;
	for (auto& i : binfo)
	{
		bool keep = true;
		for (auto& j : out)
		{
			if (keep)
			{
				float overlap = computeIoU(i.box, j.box);
				float r = R(i.box, j.box);
				keep = (overlap-r) <= nmsThresh;
			}
			else
				break;
		}
		if (keep) out.push_back(i);
	}
	return out;
}

std::vector<BBoxInfo> nonMaximumSuppression(const float nmsThresh, std::vector<BBoxInfo> binfo)
{
    auto overlap1D = [](float x1min, float x1max, float x2min, float x2max) -> float 
	{
        if (x1min > x2min)
        {
            std::swap(x1min, x2min);
            std::swap(x1max, x2max);
        }
        return x1max < x2min ? 0 : std::min(x1max, x2max) - x2min;
    };
    auto computeIoU = [&overlap1D](BBox& bbox1, BBox& bbox2) -> float 
	{
        float overlapX = overlap1D(bbox1.x1, bbox1.x2, bbox2.x1, bbox2.x2);
        float overlapY = overlap1D(bbox1.y1, bbox1.y2, bbox2.y1, bbox2.y2);
        float area1 = (bbox1.x2 - bbox1.x1) * (bbox1.y2 - bbox1.y1);
        float area2 = (bbox2.x2 - bbox2.x1) * (bbox2.y2 - bbox2.y1);
        float overlap2D = overlapX * overlapY;
        float u = area1 + area2 - overlap2D;
        return u == 0 ? 0 : overlap2D / u;
    };

    std::stable_sort(binfo.begin(), binfo.end(),
                     [](const BBoxInfo& b1, const BBoxInfo& b2) { return b1.prob > b2.prob; });
    std::vector<BBoxInfo> out;
    for (auto& i : binfo)
    {
        bool keep = true;
        for (auto& j : out)
        {
            if (keep)
            {
                float overlap = computeIoU(i.box, j.box);
                keep = overlap <= nmsThresh;
            }
            else
                break;
        }
        if (keep) out.push_back(i);
    }
    return out;
}

std::vector<BBoxInfo> nmsAllClasses(const float nmsThresh,
	std::vector<BBoxInfo>& binfo,
	const uint32_t numClasses)
{
    std::vector<BBoxInfo> result;
    std::vector<std::vector<BBoxInfo>> splitBoxes(numClasses);
    for (auto& box : binfo)
    {
        splitBoxes.at(box.label).push_back(box);
    }

    for (auto& boxes : splitBoxes)
    {
		boxes = nonMaximumSuppression(nmsThresh, boxes);
        result.insert(result.end(), boxes.begin(), boxes.end());
    }

    return result;
}

//==================================//
//		Seq-NMS Functions			//
//==================================//

/*==================================//
	## build_box_sequences
	Build bounding box sequences across frames. A sequence is a set of boxes that are linked in a video
    where we define a linkage as boxes in adjacent frames (of the same class) with IoU above linkage_threshold (0.5 by default).
    Args
	- boxes                 : Vector of shape (num_frames, num_boxes, 4) containing the boxes in (x1, y1, x2, y2) format. 
	- scores                : Vector of shape (num_frames, num_boxes) containing the confidence score for each box.
	- linkage_threshold     : Threshold for the IoU value to determine if two boxes in neighboring frames are linked 
    Returns 
	- A list of shape (num_frames - 1, num_boxes, k, 1) where k is the number of edges to boxes in neighboring frame (s.t. 0 <= k <= num_boxes at f+1)
	and last dimension gives the index of that neighboring box.
*/
BoxGraph build_box_sequences(
	const std::deque<std::vector<BBoxInfo>>& clip_boxes,
	float linkThresh)
{
	BoxGraph box_graph;
	std::vector<int> edges;

	std::vector<float> areas_i;
	std::vector<float> areas_i1;
	
	for(int i = 0; i < clip_boxes.size() - 1; i++){
		std::vector<BBoxInfo> boxes_i = clip_boxes[i]; // "Boxes"
		std::vector<BBoxInfo> boxes_i1 = clip_boxes[i+1]; // "Queries"

		if(i == 0){
			// Calculate areas for boxes in current frame
			std::vector<float> areas_i = compute_areas<float>(boxes_i);
		}else{
			areas_i = areas_i1;
		}

		// calculate areas for boxes in next frame/	query
		areas_i1 = compute_areas<float>(boxes_i1);
		std::vector<std::vector<int>> adjacency_mat;
		for(int ii = 0; ii < boxes_i.size(); ii++){
			std::vector<float> overlaps = compute_overlap(
				boxes_i,
				boxes_i1,
				areas_i1)[0];

			// add linkage if IoU greater than threshold and boxes have same class  
			std::vector<int> edges;
			for(int iii = 0; iii < overlaps.size(); iii++){
				float IoU = overlaps[iii];
				if(IoU > linkThresh && boxes_i1[ii].classId == boxes_i[ii].classId){
					edges.push_back(iii);
				}
			}
			adjacency_mat.push_back((edges));
		}
		box_graph.push_back(adjacency_mat);
	}
	return box_graph;
}


/*  Given graph of all linked boxes, find the best sequence in the graph. The best sequence 
    is defined as the sequence with the maximum score across an arbitrary number of frames.
    We build the sequences back to front from the last frame to easily capture start of new sequences/
    Condition to start of new sequence: 
        if there are no edges from boxes in frame t-1, then the box in frame t must be the start of a new sequence.
        This assumption is valid since all scores are positive so we can always improve a sequence by increasing its length. 
        Therefore if there are links to a box from previous frames, we can always build a better path by extending it s.t. 
        the box cannot be the start of a new best sequence. 
    Args
        box_graph             : list of shape (num_frames - 1, num_boxes, k) returned from build_box_sequences that contains box sequences 
        scores                : Vector of shape (num_frames, num_boxes) containing the label for the corresponding box. 
    Returns 
        seq_frame_idx, best_sequence, best_score
*/
std::tuple<int, std::vector<int>, float> seq_selection(
    const BoxGraph& box_graph, 
    std::vector<std::vector<float>>& scores)
{
    // list of tuples storing score up to current frame and path up to current frame.
    // Dynamically built best paths through box graph are added, starting from the end frame
    // s.t we can determine the beginning of sequences i.e. if there are no links 
    // to a box from previous frames, then it is a candidate for starting a sequence 
    std::vector<std::vector<Sequence>> max_score_paths;
	
    // list of all independent sequences where a given row corresponds to starting frame
    std::vector<std::vector<Sequence>> seq_roots;
	if (scores.back().empty()) return {0, {}, 0.f};

    // starting from the current frame, build base paths consisting of a single node 
    for(int i = 0; i < scores.back().size(); i++){
        max_score_paths.push_back({{scores.back()[i], {i}}});
    }

    int last_frame = box_graph.size() - 1;
	// Building path from current frame backwards
    for(int reverse_idx = last_frame; reverse_idx >= 0; reverse_idx--){
		std::vector<Sequence> ith_maximal_path;
		std::vector<std::vector<int>> frame_edges = box_graph[reverse_idx];
        std::vector<bool> used_in_seq(max_score_paths.back().size(), 0);
		
		int frame_idx = last_frame - reverse_idx; 

		for(int box_idx = 0; box_idx < frame_edges.size(); box_idx++){
			std::vector<int> box_edges = frame_edges[box_idx]; // Connections to adjacent frame
			if(box_edges.empty()){ // No edges for current box so consider it a max path consisting of a single node 
				add_score_so_far(scores, ith_maximal_path, {box_idx}, 0, frame_idx, box_idx);
			}else{
				for(int i = 0; i < box_edges.size(); i++){
					used_in_seq[box_edges[i]] = 1; // marking if an edge is used in a sequence
				}
				
				std::vector<float> prev_scores;
				// Getting connection scores from previous frame
				for(auto bidx : box_edges){
					prev_scores.push_back(max_score_paths.back()[bidx].score);
				}
				
				int prev_idx = argmax(prev_scores); // loc of best match
				float score_so_far;
				std::vector<int> path_so_far;
				if (box_edges[prev_idx] > (max_score_paths.back().size() - 1)){
					score_so_far = 0;
				}else{
					score_so_far = max_score_paths.back()[box_edges[prev_idx]].score;
					path_so_far  = max_score_paths.back()[box_edges[prev_idx]].path;
				}
				 
				path_so_far.push_back(box_idx);
				
				add_score_so_far(scores, ith_maximal_path,
					path_so_far, score_so_far, 
					frame_idx, box_idx);
			}
		}
		/* 	new sequence roots for boxes in frame at frame_idx + 1 
			that did not have links from boxes in frame_idx */
		std::vector<Sequence> new_seq_roots;
		for (int i = 0; i < used_in_seq.size(); i++){
			int flag = used_in_seq[i];
			if (flag == 0){
				new_seq_roots.push_back(max_score_paths.back()[i]);
			}
		}
		seq_roots.push_back(new_seq_roots); 
        max_score_paths.push_back(ith_maximal_path);
    }
	// add sequences starting in begining frame as roots
	seq_roots.push_back(max_score_paths.back());

	// reverse sequence roots since built sequences from back to front 
	std::reverse(std::begin(seq_roots), std::end(seq_roots));

	// iterate sequence roots to find sequence with max score 
	float best_score = 0;
	int seq_frame_idx = 0;
	std::vector<int> best_seq;
	for(int i = 0; i < seq_roots.size(); i++){
		std::vector<Sequence> frame_sequences = seq_roots[i];
		if (frame_sequences.empty()) continue;
		
		std::vector<float> frame_scores;
		for(auto sequence : frame_sequences){
			frame_scores.push_back(sequence.score);
		} 
		float max_idx = argmax(frame_scores); // i`_t
		Sequence frame_best_seq = frame_sequences[max_idx];
		if (frame_best_seq.score > best_score){
			best_score = frame_best_seq.score;
			best_seq = frame_best_seq.path;
			// Why so many reverses?
			std::reverse(std::begin(best_seq), std::end(best_seq));
			seq_frame_idx = i;
		}
	}
	return {seq_frame_idx, best_seq, best_score};
}

/*  Given a sequence, rescore the confidence scores according to the score_metric.
    Args
        sequence                    : The best sequence containing indices of boxes 
        scores                      : Vector of shape (num_frames, num_boxes) containing the label for the corresponding box. 
        seq_frame_idx        : The index of the frame where the best sequence begins 
        best_score                  : The summed score of boxes in the sequence 
*/
void rescore_seq(
	const std::vector<int>& path,
	std::vector<std::vector<float>>& scores,
	std::deque<std::vector<BBoxInfo>>& clip_boxes,
	const int& seq_frame_idx,
	float seq_score
)
{
	float avg_score = seq_score / path.size();
	clip_boxes[seq_frame_idx][path[0]].prob = avg_score;
	for (int i = 0; i < path.size() && seq_frame_idx+i < scores.size(); i++){
		int box_idx = path[i];
		scores[seq_frame_idx+i][box_idx] = avg_score;
	}
}

/*  Given a sequence, remove its connections in box graph (create graph of linked boxes across frames).
    Args
        sequence_to_delete  : The best sequence containing indices of boxes to be deleted
        seq_frame_idx		: The index of the frame where the best sequence begins 
        scores				: Vector of shape (num_frames, num_boxes) containing the label for the corresponding box. 
        boxes				: Vector of shape (num_frames, num_boxes, 4) containing the boxes in (x1, y1, x2, y2) format.
        box_graph			: Vector of shape (num_frames - 1, num_boxes, k) returned from build_box_sequences that contains box sequences 
        suppress_threshold	: Threshold for suprresing boxes that have an IoU with sequence boxes greater than the threshold 
    Returns 
        None
*/
void delete_seq(
	std::vector<int>& seq_to_del,
	int seq_frame_idx,
	std::deque<std::vector<BBoxInfo>>& clip_boxes,
	BoxGraph& box_graph,
	float suppressThresh=0.3
){
	for(int i = 0; i < seq_to_del.size(); i++){
		int other_idx = i + seq_frame_idx;
		int box_idx = seq_to_del[i];
		
		if (other_idx >= clip_boxes.size()) break;

		std::vector<BBoxInfo> other_boxes = clip_boxes[other_idx];
		std::vector<float> box_areas = compute_areas<float>(other_boxes);
		
		float seq_box_area = box_areas[box_idx];
		BBoxInfo seq_box = clip_boxes[other_idx][box_idx];
		std::vector<BBoxInfo> seq_box_v{seq_box};

		std::vector<float> overlap = compute_overlap(seq_box_v, clip_boxes[other_idx], box_areas)[0];

		std::vector<float> deletes;
		for(int ii = 0; ii < overlap.size(); ii++){
			if(overlap[ii] >= suppressThresh){
				deletes.push_back(ii);
			}
		}

		if (other_idx < box_graph.size()){
			for(auto delete_idx : deletes) box_graph[other_idx][delete_idx]={};
		}
		if (i > 0 || seq_frame_idx > 0){
			for(auto prior_box : box_graph[other_idx - 1]){
				for(auto delete_idx : deletes){
					if (std::count(prior_box.begin(), prior_box.end(), delete_idx))
					{
						prior_box.erase(
							std::remove(prior_box.begin(), prior_box.end(), delete_idx), 
							prior_box.end());	
					}
				}
			}
		}

	}
}

std::vector<BBoxInfo> seq_nms(
	std::deque<std::vector<BBoxInfo>>& clip_boxes, 
	const float nmsThresh, 
	const float linkThresh)
{
	BoxGraph box_graph = build_box_sequences(clip_boxes, linkThresh);
	std::vector<std::vector<float>> scores = bbinfo_to_scores(clip_boxes);
	while(1){
		auto [temp_frame_idx, temp_seq, temp_score] = 
			seq_selection(box_graph, scores); // Step 1
		if (temp_seq.size() <= 1) break;
		rescore_seq(temp_seq, scores, clip_boxes, temp_frame_idx, temp_score); // Step 2
		delete_seq(temp_seq, temp_frame_idx, clip_boxes, box_graph);
	}
	return diou_nms(nmsThresh, clip_boxes[0]); // Step 3
};

