#include "IPCamera.h"
#include "argparse.h"
#include "opencv2/highgui.hpp"
#include <unistd.h>

using namespace std;
using namespace cv;

IPCamera ipcam;

void sendImages( const string &filename)
{
    VideoCapture cap(filename );
    if( !cap.isOpened() )  {
        cout << "Can not open video " << endl;
        return;
    }

    cout << "Streaming images to : " << ipcam.getIPAddress() << " Port " << 
	      ipcam.getPort() << endl;

    auto time0 = getTickCount();
    Mat frame;
    int frameCount = 0;
    while(1) {
        cap >>  frame;
        if( !frame.empty() ) {
            ipcam.sendImage(frame);
        }
	cout << "Sending frame: " << frameCount++ << endl;
    }
    auto time1 = getTickCount();
    auto timeTaken = (time1-time0)/(double)getTickFrequency();
    double fps     = frameCount/(double)timeTaken;

    cout << "FPS: " << fps << endl;


    cap.release();
}

int main(int argc, const char **argv)
{
    argparse::ArgumentParser parser("ipcam", "IP Camera");

    parser.add_argument("-i", "--movie",   "Movie to be send to Webcam", true);
    parser.add_argument("-a", "--address", "UDP address", false);
    parser.add_argument("-b", "--bitrate", "Video bitrate", false);
    parser.add_argument("-p", "--port",    "Port number", false);
    parser.add_argument("-f", "--fps",     "Ffames per second", false);
    parser.enable_help();

    auto err = parser.parse(argc, argv);
    if( err) {
        cout << "Error in the arguments" << endl;
        parser.print_help();
        return err;
    }

    if( parser.exists("h") ) {
        parser.print_help();
        return err;
    }

    if( parser.exists("a") ) {
        auto addr = parser.get<std::string>("address");
        ipcam.setIPAddress(addr);
    }

    if( parser.exists("p") ) {
        auto port = parser.get<int>("port");
        ipcam.setPort(port);
    }

    if( parser.exists("f") ) {
        auto fps = parser.get<int>("fps");
        ipcam.setFPS(fps);
    }

    string filename;
    if( parser.exists("i") ) {
        filename  = parser.get<string>("movie");
    }

    sendImages( filename);

    return 0;
}
