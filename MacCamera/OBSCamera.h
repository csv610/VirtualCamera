#pragma once

#include <opencv2/opencv.hpp>
#include <unistd.h>
#include <string>
#include <thread>
#include <future>
#include <memory>
#include <zmq.hpp>

//#include "BlockingQueue.h"
//#include "StopWatch.h"

class OBSCamera
{
public:
    OBSCamera();
    ~OBSCamera();
    void sendImage( const cv::Mat &img);

private:
    int width  = 1920;
    int height = 1080;
    zmq::context_t context{1};
    std::thread *sendThread;
    std::vector<std::future<std::string>> send_futures;
    std::vector<std::future<cv::Mat>>     recv_futures;
    std::string mat2str( const cv::Mat &mat);
    int send_string(const std::string &data);
    std::string encode( const cv::Mat &frame);
    void send_encoded_string();
    zmq::socket_t *sendsocket, *recvsocket;
};
