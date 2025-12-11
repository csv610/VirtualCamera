#include <stdio.h>
#include <stdlib.h>
#include<opencv2/opencv.hpp>
#include <iostream>
#include <optional>
#include <unistd.h>
#include <string>
#include <thread>
#include <future>
#include <memory>
#include <zmq.hpp>
#include "VirtualCamera.h"
#include "../../Utils/StopWatch.h"

using namespace std;
using namespace cv;

vector<future<Mat>>   recv_futures;
int height = 1080;
int width  = 1920;

Mat decode( const string &data)
{
    Mat mat = Mat(height, width, CV_8UC3, const_cast<char*>(data.c_str()));
    return mat;
}

string recv_string(zmq::socket_t &socket)
{
    const std::string ack = "y";
    zmq::message_t request;
    socket.recv(request, zmq::recv_flags::none);
    socket.send(zmq::buffer(ack), zmq::send_flags::none);
    auto data  = request.to_string();
    return data;
}

void recv_frames()
{
    zmq::context_t context{1};
    zmq::socket_t socket{context, zmq::socket_type::rep};
    socket.bind("tcp://*:5555");

    recv_futures.clear();

    for(;;) {
        auto data  = recv_string(socket);
        recv_futures.emplace_back(std::async(std::launch::async, decode, data));
    }
}

void sendFrames()
{
    std::optional<std::string> device;

    VirtualCamera cam(width, height, 24, libyuv::FOURCC_24BG, device);

    std::thread recvThread( recv_frames );

    StopWatch watch;
    watch.start();

    size_t frameID = 0;
    while(1) {
        if( frameID < recv_futures.size() ) {
            auto frame = recv_futures[frameID++].get();
            cam.send(frame.data);
	    if( frameID%1000 == 0) {
                watch.stop();
                double t = watch.getSeconds();
		double fps = frameID/t;
		cout << frameID << " " << fps << "\n";
		watch.resume();
	    }
        }
    }
    recvThread.join();
}

int main(int argc, const char **argv)
{
    sendFrames();
    return 0;
}
