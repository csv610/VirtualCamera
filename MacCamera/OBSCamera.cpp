#include "OBSCamera.h"

using namespace std;
using namespace cv;

OBSCamera :: OBSCamera()
{
    sendsocket = new zmq::socket_t(context, zmq::socket_type::req);
    sendsocket->connect("tcp://localhost:5555");
    sendThread = new std::thread(&OBSCamera::send_encoded_string, this);
}
OBSCamera :: ~OBSCamera()
{
    if( sendThread ) {
        sendThread->join();
    }
}

string OBSCamera :: mat2str( const Mat &mat)
{
    cv::Size size = mat.size();
    size_t npixels = size.width * size.height * mat.channels();
    std::vector<uchar> data(mat.ptr(), mat.ptr() + npixels);
    std::string str(data.begin(), data.end());
    return str;
}

int OBSCamera :: send_string(const string &data)
{
    sendsocket->send(zmq::buffer(data), zmq::send_flags::none);
    zmq::message_t ack{};
    sendsocket->recv(ack, zmq::recv_flags::none);
    return 0;
}

string OBSCamera :: encode(const Mat &frame)
{
    string data;
    if( (frame.cols != width)  || (frame.rows != height) ) {
        Mat dst;
        resize(frame, dst, Size(width, height), 0.0, 0.0, INTER_CUBIC);
        data = mat2str(dst);
    } else
        data = mat2str(frame);

    return data;
}

void OBSCamera :: send_encoded_string()
{
    size_t frameID = 0;

    for(;;) {
        if( frameID < send_futures.size() ) {
            auto data = send_futures[frameID++].get();
            send_string( data );
        } else {
            usleep(100);
        }
    }
}

void OBSCamera :: sendImage( const Mat &frame)
{
    send_futures.emplace_back(std::async(std::launch::async, &OBSCamera::encode, this, frame));
}
