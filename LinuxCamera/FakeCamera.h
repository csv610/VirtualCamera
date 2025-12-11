#pragma once

#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <assert.h>

#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

//
////////////////////////////////////////////////////////////////////////////////
// Idea borrowed from: //https://github.com/floe/deepbacksub
//
// Code written by:  Chaman SIngh Verma
// Date           :  22 Jan, 2021
// Place          :  Mountain View, CA
//
// Usage:
//
//  FakeCamera  camera;
//
//  camera.setFPS(30);   // Default FPS
//  camera.sendMovie(mp4filename); // Any file which ffmpeg can understand
//
//  Known problem:
//  At present, we can not kill data unloading abruptly and start next movie.
//  The program will generate many error messages and freeze on the outout.
//  The sending, however, will continue.
////////////////////////////////////////////////////////////////////////////////

class FakeCamera
{
public:
    FakeCamera();
    ~FakeCamera();

    void setDevice( const std::string &str)
    {
        device = str;
    }

    void setImageSize( int w, int h)
    {
        width = w;
        height = h;
    }
    void setFPS( int f ) { fps = f; }

    void sendImage(cv::Mat img);
    void sendMovie(const std::string &f);

private:
    std::string device = "/dev/video0";
    int width = 0, height = 0;
    int fps = 30.0;
    int fdwr = 0;
    void loopback_init();
    void print_format(struct v4l2_format*vid_format);
    cv::Mat rgb_to_yuyv( cv::Mat input);
};

