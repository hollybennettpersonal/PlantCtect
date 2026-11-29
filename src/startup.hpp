#include "config_parser.hpp"
#include "network_core.hpp"
#include "tiswrapper.hpp"
#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <string>
#include <map>
#include <fstream>
#include <iostream>
#include <ctime>

void detect_valves( Config * config);