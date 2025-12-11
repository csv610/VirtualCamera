#include "OBSCamera.h"

using namespace cv;

int sendframes( const std::string &filename)
{
    VideoCapture cap(filename);
    if(!cap.isOpened())
        return -1;

    OBSCamera camera;
    std::cout << "Camera Ready " << std::endl;

    size_t index = 0;
    for(;;)
    {
        Mat frame;
        cap >> frame;
        if( frame.empty() ) break;
	camera.sendImage(frame);
        usleep(1000000/30.0);
    }
    cap.release();
    return 0;
}


int main(int argc, const char **argv)
{
    int id = fork();

    if( id ) 
	system( "obs_cam");
    else
        sendframes(argv[1]);

    return 0;
}
