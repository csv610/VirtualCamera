#include "FakeCamera.h"
#include <opencv2/videoio.hpp>
#include <opencv2/highgui.hpp>

#include <iostream>
#include <unistd.h>

using namespace cv;
using namespace std;

FakeCamera:: FakeCamera()
{
}

FakeCamera:: ~FakeCamera()
{
    if( fdwr >= 0)
        close(fdwr);
}

void FakeCamera :: print_format(struct v4l2_format*vid_format)
{
    printf("vid_format->type                = %d\n",	vid_format->type );
    printf("vid_format->fmt.pix.width       = %d\n",	vid_format->fmt.pix.width );
    printf("vid_format->fmt.pix.height      = %d\n",	vid_format->fmt.pix.height );
    printf("vid_format->fmt.pix.pixelformat = %d\n",	vid_format->fmt.pix.pixelformat);
    printf("vid_format->fmt.pix.sizeimage   = %d\n",	vid_format->fmt.pix.sizeimage );
    printf("vid_format->fmt.pix.field       = %d\n",	vid_format->fmt.pix.field );
    printf("vid_format->fmt.pix.bytesperline= %d\n",	vid_format->fmt.pix.bytesperline );
    printf("vid_format->fmt.pix.colorspace  = %d\n",	vid_format->fmt.pix.colorspace );
    printf("\n");
}

void FakeCamera:: loopback_init()
{
    struct v4l2_capability vid_caps;
    struct v4l2_format vid_format;

    int w = width;
    int h = height;

    size_t linewidth = w * 2;
    size_t framesize = h * linewidth;

    fdwr = open(device.c_str(), O_RDWR | O_TRUNC);

    if( fdwr < 0) {
        cout << "Error: Device not open" << endl;
        cout << "Did you run on command line:  sudo modprobe v4l2loopback devices=2 # will create two fake webcam devices " << endl;
        return;
    }

    assert(fdwr >= 0);

    int ret_code = 0;
    ret_code = ioctl(fdwr, VIDIOC_QUERYCAP, &vid_caps);
    assert(ret_code != -1);

    memset(&vid_format, 0, sizeof(vid_format));

    ret_code = ioctl(fdwr, VIDIOC_G_FMT, &vid_format);

    vid_format.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    vid_format.fmt.pix.width = w;
    vid_format.fmt.pix.height = h;
    vid_format.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    vid_format.fmt.pix.sizeimage = framesize;
    vid_format.fmt.pix.field = V4L2_FIELD_NONE;
    vid_format.fmt.pix.bytesperline = linewidth;
    vid_format.fmt.pix.colorspace = V4L2_COLORSPACE_SRGB;

    ret_code = ioctl(fdwr, VIDIOC_S_FMT, &vid_format);
    assert(ret_code != -1);

    print_format(&vid_format);
}

cv::Mat FakeCamera :: rgb_to_yuyv( cv::Mat input )
{
    cv::Mat tmp;
    cv::cvtColor(input, tmp, COLOR_RGB2YUV);
    std::vector<cv::Mat> yuv;
    cv::split(tmp,yuv);
    cv::Mat yuyv(tmp.rows, tmp.cols, CV_8UC2);
    uint8_t* outdata = (uint8_t*)yuyv.data;
    uint8_t* ydata = (uint8_t*)yuv[0].data;
    uint8_t* udata = (uint8_t*)yuv[1].data;
    uint8_t* vdata = (uint8_t*)yuv[2].data;
    for (unsigned int i = 0; i < yuyv.total(); i += 2) {
        uint8_t u = (uint8_t)(((int)udata[i]+(int)udata[i+1])/2);
        uint8_t v = (uint8_t)(((int)vdata[i]+(int)vdata[i+1])/2);
        outdata[2*i+0] = ydata[i+0];
        outdata[2*i+1] = v;
        outdata[2*i+2] = ydata[i+1];
        outdata[2*i+3] = u;
    }
    return yuyv;
}

void FakeCamera:: sendImage(cv::Mat img)
{
    if( img.empty() ) return;

    assert(img.channels() == 3);

    int w = img.cols;
    int h = img.rows;

    if( w != width && h != height) {
        width  = w;
        height = h;
        loopback_init();
    }

    cv::Mat yuv =  rgb_to_yuyv(img);

    int framesize = yuv.step[0]*yuv.rows;
    while (framesize > 0) {
        int ret = write( fdwr, yuv.data, framesize);
        framesize -= ret;
    }
}

void FakeCamera::sendMovie( const string &filename)
{
    VideoCapture cap(filename);
    if (!cap.isOpened())
    {
        std::cout  << "Could not open the input video: " << endl;
        return;
    }

    FakeCamera cam;
    Mat frame;
    int ncount = 0;
    int sleeptime = 1000000.0/fps;
    while(1) {
        cap >> frame;
        if (frame.empty()) break;
        cam.sendImage(frame);
        ncount++;
        cout << "\rFrame: " << ncount << flush;
	usleep(sleeptime);
    }
    cap.release();
    cout << ncount << endl;
}


int main(int argc, char* argv[])
{
    FakeCamera  camera;
    camera.sendMovie(argv[1]);

    return 0;
}

