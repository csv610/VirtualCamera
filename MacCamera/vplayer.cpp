#include <opencv2/opencv.hpp>
#include <unistd.h>
#include <string>
#include <thread>
#include <future>
#include <memory>
#include <zmq.hpp>

#include "../Utils/StopWatch.h"

using namespace cv;
using namespace std;

vector<future<string>> send_futures;
vector<future<Mat>>    recv_futures;

int width  = 1920;
int height = 1080;

string mat2str( const Mat &mat)
{
    cv::Size size = mat.size();
    size_t npixels = size.width * size.height * mat.channels();
    std::vector<uchar> data(mat.ptr(), mat.ptr() + npixels);
    std::string str(data.begin(), data.end());
    return str;
}

int send_string(zmq::socket_t &socket, const string &data)
{
    socket.send(zmq::buffer(data), zmq::send_flags::none);
    zmq::message_t ack{};
    socket.recv(ack, zmq::recv_flags::none);
    return 0;
}

string encode( const Mat &frame)
{
//  ImageBase64 base64;
//  string data = base64.convert(frame);

    string data;
    if( (frame.cols != width)  || (frame.rows != height) ) {
        Mat dst;
	int newheight = 1080;
	int newwidth  = 1920;
	resize(frame, dst, Size(newwidth, newheight), 0.0, 0.0, INTER_CUBIC);
        data = mat2str(dst);
    } else 
        data = mat2str(frame);

    return data;
}

void send_encoded_string()
{
    zmq::context_t context{1};
    zmq::socket_t socket{context, zmq::socket_type::req};
    socket.connect("tcp://localhost:5555");

    size_t frameID = 0;

    for(;;) {
        if( frameID < send_futures.size() ) {
            auto data = send_futures[frameID++].get();
            send_string(socket, data );
        } else {
            usleep(100);
        }
    }
}


Mat decode( const string &data)
{
//  ImageBase64 base64;
//  auto mat = base64.convert(data);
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

void drawFrames()
{
    string winname = "Video";
    namedWindow(winname,1);

    std::thread recvThread( recv_frames );

    StopWatch watch;
    watch.start();

    size_t frameID = 0;
    while(1) {
        if( frameID < recv_futures.size() ) {
            auto frame = recv_futures[frameID++].get();
            imshow( winname, frame);
            waitKey(1);

	    if( frameID%100 == 0) {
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

int readFrames( const std::string &filename)
{
    VideoCapture cap(filename);
    if(!cap.isOpened())
        return -1;

    std::thread sendThread(send_encoded_string);
    send_futures.clear();
    size_t index = 0;
    for(;;)
    {
        Mat frame;
        cap >> frame;
        if( frame.empty() ) break;
        send_futures.emplace_back(std::async(std::launch::async, encode, frame));
        usleep(1000000/30.0);
    }
    sendThread.join();
    cap.release();
}

int main(int argc, const char **argv)
{
    int id = fork();
    if( id )
        drawFrames();
    else {
        readFrames(argv[1]);
    }

    return 0;
}
