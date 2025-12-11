#include "argparse.h"
#include "opencv2/highgui.hpp"
#include <unistd.h>

using namespace std;
using namespace cv;

int main(int argc, const char **argv)
{
//  VideoCapture cap("udp://127.0.0.1:1234");
    VideoCapture cap(0);
    if( !cap.isOpened() ) {
        cout << "Can not open url " << endl;
        return;
    }

    namedWindow( "WebCam", WINDOW_AUTOSIZE );

    Mat frame;
    while(1) {
        cap >> frame;
        if( !frame.empty() ) {
            imshow("WebCam", frame);
            waitKey(1);
        }
    }
    cap.release();
    return 0;
}

