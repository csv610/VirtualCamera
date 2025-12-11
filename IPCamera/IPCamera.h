#pragma once

#include <string>
#include <thread>

#include "../Utils/SimpleLogger.h"

extern "C"
{
#include "libavcodec/avcodec.h"
#include "libavdevice/avdevice.h"
#include "libavutil/imgutils.h"
#include "libswscale/swscale.h"
}

#include <opencv2/core.hpp>

enum class RecordStatus
{
    not_started, recording, paused, finished, stopped
};

class IPCamera
{
public:
    IPCamera();
    ~IPCamera();

    void setIPAddress( const std::string &a)  {
        ipaddress= a;
    }
    std::string getIPAddress() const { return ipaddress;}

    void setPort( int p) {
        port = p;
    }

    int getPort() const { return port;}

    void setFPS( int f)  {
        fps  = f;
    }
    int getFPS() const { return fps; }

    void setLogLevel(int l) {
        loglevel = l;
    }

    void setBitrate( int b) { bitrate = b; }

    void  sendMovie( const std::string &m) {
        movieName = m;
    }

    void  sendImage( cv::Mat img);

    int   start();
    int   stop();
    int   pause();

private:
    int   init();
    std::thread  camthread;
    RecordStatus  status;
    SimpleLogger *logger = nullptr;

    AVFrame *inFrame = nullptr;
    AVCodec *decoder = nullptr;
    AVCodecContext *dec_ctx = nullptr;
    AVFormatContext *dec_fmt_ctx = nullptr;

    AVFrame *outFrame = nullptr;
    AVCodec *encoder = nullptr;
    AVFormatContext *enc_fmt_ctx = nullptr;
    AVCodecContext *enc_ctx = nullptr;

    AVDictionary *options;
    SwsContext* swsCtx  = nullptr;
    AVStream *vstream   = nullptr;

    std::string  movieName;
    std::string  outfile;
    std::string ipaddress = "127.0.0.1";
    int port = 1234;

    int fps = 30;
    int videoStreamIndex;
    bool recording = true;

    int    loglevel;
    int    width  = 1920;
    int    height = 1080;
    AVPixelFormat inPixFormat = AV_PIX_FMT_BGR24;

    size_t frameID;
    size_t bitrate = 2000000;

    uint8_t *videoBuf;

    std::thread *processThread;

    int  openInput();
    int  openOutput();
    int processPacket( AVPacket *pkt);
};

