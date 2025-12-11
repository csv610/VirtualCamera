#include <iostream>
#include <unistd.h>

#include "IPCamera.h"

using namespace std;

void start_virtual_cam()
{
//  system( "vircam");
}

IPCamera::IPCamera()
{
    camthread = std::thread( start_virtual_cam );
    av_register_all();
    avcodec_register_all();
    avdevice_register_all();

    status = RecordStatus::not_started;
}

IPCamera::~IPCamera()
{
    if( dec_fmt_ctx ) {
        avformat_close_input(&dec_fmt_ctx);
        avformat_free_context(dec_fmt_ctx);
        dec_fmt_ctx = nullptr;
    }
    camthread.join();
}

int IPCamera::init()
{
    status = RecordStatus::not_started;
    openInput();
    openOutput();

    return 0;
}

int IPCamera::openInput()
{
    if( movieName.empty() ) return 1;

    int ret = 0;
    options = nullptr;

    AVInputFormat *in_fmt = nullptr;

    string infile = movieName;

    dec_fmt_ctx = avformat_alloc_context();
    ret = avformat_open_input(&dec_fmt_ctx, infile.c_str(), nullptr, &options);
    if(ret != 0)
    {
        cout<<"Error in opening input device \n";
        return ret;
    }

    ret = av_dict_set( &options, "preset", "medium", 0 );
    if(ret < 0)
    {
        cout<<"Error in setting preset values \n";
        return ret;
    }

    ret = avformat_find_stream_info(dec_fmt_ctx,nullptr);
    if(ret < 0)
    {
        cout<<"Error: Unable to find the stream information \n";
        return ret;
    }

    videoStreamIndex = -1;
    for(int i = 0; i < dec_fmt_ctx->nb_streams; i++ ) // find video stream posistion/index.
    {
        if( dec_fmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO )
        {
            videoStreamIndex = i;
            break;
        }
    }
    if( videoStreamIndex == -1)
    {
        cout<<"Error: unable to find the video stream index \n";
        return -1;
    }

    dec_ctx = dec_fmt_ctx->streams[videoStreamIndex]->codec;

    decoder = avcodec_find_decoder(dec_ctx->codec_id);
    if( decoder == nullptr )
    {
        cout<<"Error: unable to find the decoder \n";
        return 1;
    }

    ret = avcodec_open2(dec_ctx, decoder, nullptr);
    if( ret < 0 )
    {
        cout<<"Error: unable to open the av codec \n";
        return ret;
    }

    av_dump_format(dec_fmt_ctx, 0,infile.c_str(),0);

    inFrame = av_frame_alloc();
    if( !inFrame )
    {
        cout<<"Error: unable to allocate frame \n";
        return 1;
    }

    width  = dec_ctx->width;
    height = dec_ctx->height;
    inPixFormat = dec_ctx->pix_fmt;

    return 0;
}

int IPCamera::openOutput()
{
    int ret = 0;
    outfile = "udp://" + ipaddress + ":" + to_string(port);

    AVInputFormat *fmt = nullptr;
    fmt = av_find_input_format("mpegts");

    enc_fmt_ctx = nullptr;
    avformat_alloc_output_context2(&enc_fmt_ctx, nullptr, "mpegts", outfile.c_str());
    if (!enc_fmt_ctx)
    {
        cout<<"Error in allocating av format output context \n";
        return 1;
    }

    vstream = avformat_new_stream(enc_fmt_ctx,nullptr);
    if( !vstream )
    {
        cout<<"error in creating a av format new stream \n";
        return 3;
    }

    std::string videocodec = "mpeg2video";

    encoder = avcodec_find_encoder_by_name(videocodec.c_str());
    if( !encoder )
    {
        cout<<"Error in finding the av codecs. try again with correct codec \n";
        return 4;
    }

    vstream->codec = avcodec_alloc_context3(encoder);

    /* set property of the video file */
    enc_ctx = vstream->codec;
    enc_ctx->codec_id      = encoder->id;
    enc_ctx->codec_type    = AVMEDIA_TYPE_VIDEO;
    enc_ctx->pix_fmt       = AV_PIX_FMT_YUV420P;
    enc_ctx->bit_rate      = bitrate;
    enc_ctx->width         = width;
    enc_ctx->height        = height;
    enc_ctx->time_base.num = 1;
    enc_ctx->time_base.den = fps;

    /* Some container formats (like MP4) require global headers to be present
       Mark the encoder so that it behaves accordingly. */

    if ( enc_fmt_ctx->oformat->flags & AVFMT_GLOBALHEADER)
    {
        enc_ctx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    ret = avcodec_open2(enc_ctx, encoder, nullptr);
    if( ret < 0)
    {
        cout<<"Error in opening the avcodec \n";
        return 5;
    }

    /* create empty video file */
    if ( !(enc_fmt_ctx->flags & AVFMT_NOFILE) )
    {
        if( avio_open2(&enc_fmt_ctx->pb, outfile.c_str(), AVIO_FLAG_WRITE,nullptr, nullptr) < 0 )
        {
            cout<<"Error in creating the video file" << outfile << endl;;
            return 6;
        }
    }

    if(!enc_fmt_ctx->nb_streams)
    {
        cout<<"Error: output file dose not contain any stream \n";
        return 7;
    }

    // important, to generate *.m3u8 and *.mpd files.
    if (!(enc_fmt_ctx->url = av_strdup(outfile.c_str()))) {
        cerr << "Error: Could not allocate url " << endl;
        return 8;
    }

    // Important: mp4 container or some advanced container file required header information
    ret = avformat_write_header(enc_fmt_ctx, &options);
    if(ret < 0)
    {
        cout<<"Error in writing the header context \n";
        return ret;
    }

    av_dump_format(enc_fmt_ctx, 0,outfile.c_str(),1);

    outFrame = av_frame_alloc();
    if( !outFrame )
    {
        cout<<"Error: unable to release the avframe resources for outframe \n";
        return 9;
    }

    outFrame->format = AV_PIX_FMT_YUV420P;
    outFrame->width  = width;
    outFrame->height = height;

    size_t nbytes = av_image_get_buffer_size(enc_ctx->pix_fmt, enc_ctx->width, enc_ctx->height,32);
    videoBuf = (uint8_t*)av_malloc(nbytes);
    if( !videoBuf )
    {
        cout<<"Error: unable to allocate memory \n";
        return 10;
    }

    ret = av_image_fill_arrays( outFrame->data, outFrame->linesize, videoBuf, AV_PIX_FMT_YUV420P, enc_ctx->width,enc_ctx->height,1 );
    if(ret < 0)
    {
        cout<<"Error in filling image array \n";
        return ret;
    }

    swsCtx = sws_getContext(width, height, inPixFormat,
                            enc_ctx->width, enc_ctx->height, enc_ctx->pix_fmt,
                            SWS_BICUBIC, nullptr, nullptr, nullptr);
    if( !swsCtx ) {
        cout<<"Error: unable to create sws context \n";
        return 11;
    }

    return 0;
}

int IPCamera :: processPacket( AVPacket *inPacket)
{
    int ret, frameFinished;
    int packet_written = 0;

    if(inPacket->stream_index != videoStreamIndex) return 1;

    ret = avcodec_decode_video2( dec_ctx, inFrame, &frameFinished, inPacket );
    if( ret < 0)
    {
        cout<<"Error: unable to decode video \n";
        return 1;
    }

    AVPacket outPacket;
    int got_picture;

    if(frameFinished)
    {
        sws_scale(swsCtx, inFrame->data, inFrame->linesize, 0, dec_ctx->height, outFrame->data, outFrame->linesize);
        av_init_packet(&outPacket);
        outPacket.data = nullptr;    // packet data will be allocated by the encoder
        outPacket.size = 0;

        avcodec_encode_video2(enc_ctx, &outPacket, outFrame, &got_picture);

        if(got_picture)
        {
            outPacket.duration = 1.00/(double)fps;
            if(outPacket.pts != AV_NOPTS_VALUE)
                outPacket.pts = av_rescale_q(outPacket.pts, vstream->codec->time_base, vstream->time_base);

            if(outPacket.dts != AV_NOPTS_VALUE)
                outPacket.dts = av_rescale_q(outPacket.dts, vstream->codec->time_base, vstream->time_base);

            outFrame->pts = frameID++;

            ret = av_write_frame(enc_fmt_ctx, &outPacket);
            if( ret)
                cout<<"Error in writing video frame \n";
            else
                packet_written = 1;

            av_packet_unref(&outPacket);
            usleep(1000000/30.0);
        } // got_picture

        av_packet_unref(&outPacket);
    } // frameFinished

    return packet_written;
}


int IPCamera::start()
{
    if( movieName.empty() ) {
        cout << "Warning: Only movies require start function" << endl;
        return 1;
    }

    if( status == RecordStatus::recording) {
        cout << "Info: Recording is on already" << endl;
        return 1;
    }

    status = RecordStatus::not_started;
    openInput();
    openOutput();

    status = RecordStatus::recording;
    int ret = 0;
    int numFrames = 5000;

    AVPacket *inPacket = av_packet_alloc();
    av_init_packet(inPacket);

    frameID = 0;

    size_t ncount = 0;
    while( 1 )
    {
        cout << ncount << endl;
        if( status != RecordStatus::recording) break;
        ret = av_read_frame( dec_fmt_ctx, inPacket );
        if( ret >= 0)
            ncount += processPacket(inPacket);
        av_packet_unref(inPacket);
        if( ncount == numFrames) {
            status = RecordStatus::finished;
            break;
        }
    }

    if( status == RecordStatus::finished  || status == RecordStatus::stopped) {
        ret = av_write_trailer(enc_fmt_ctx);
        if( ret < 0)
        {
            cout<<"Error in writing av trailer \n";
        }
    }

    return 0;
}

void IPCamera:: sendImage(cv::Mat image)
{
    status = RecordStatus::not_started;

    if( enc_fmt_ctx == nullptr) {
        width  = image.cols;
        height = image.rows;
        openOutput();
    }

    bool end_of_stream =  false;
    if( image.empty() ) end_of_stream = true;

    if( !end_of_stream ) {
        const int stride[] = { static_cast<int>(image.step[0]) };
        sws_scale(swsCtx, &image.data, stride, 0, image.rows, outFrame->data, outFrame->linesize);
        outFrame->pts = outFrame->pts++;
    }

    // encode video frame
    AVPacket outPacket;
    int got_picture = 0;

    av_init_packet(&outPacket);
    outPacket.data = nullptr;    // packet data will be allocated by the encoder
    outPacket.size = 0;

    avcodec_encode_video2(enc_ctx, &outPacket, outFrame, &got_picture);

    if(got_picture)
    {
        outPacket.duration = 1.00/(double)fps;
        if(outPacket.pts != AV_NOPTS_VALUE)
            outPacket.pts = av_rescale_q(outPacket.pts, vstream->codec->time_base, vstream->time_base);

        if(outPacket.dts != AV_NOPTS_VALUE)
            outPacket.dts = av_rescale_q(outPacket.dts, vstream->codec->time_base, vstream->time_base);

        outFrame->pts = frameID++;

        int ret = av_write_frame(enc_fmt_ctx, &outPacket);
        if(ret)
            cout<<"Error in writing video frame \n";

        av_packet_unref(&outPacket);
        usleep(1000000/30.0);
    }

    av_packet_unref(&outPacket);


    /*

    int ret = avcodec_encode_video2(vstrm->codec, &pkt, end_of_stream ? nullptr : frame, &got_pkt);
    if (ret < 0) {
        std::cerr << "fail to avcodec_encode_video2: ret=" << ret << "\n";
        return;
    }

    if (got_pkt) {
        pkt.duration = 1;
        av_packet_rescale_ts(&pkt, vstrm->codec->time_base, vstrm->time_base);
        av_write_frame(fmtCtx, &pkt);
        std::cout << frameID << '\r' << std::flush;  // dump progress
        frameID++;
    }
    av_free_packet(&pkt);
    */
}

int IPCamera :: stop()
{
    if( status == RecordStatus::recording || status == RecordStatus::paused)   {
        status = RecordStatus::stopped;
        return 0;
    }

    cout<<"Info: recording is not in progress <<  \n";

    return 1;
}

int IPCamera :: pause()
{
    if( status == RecordStatus::recording )   {
        status = RecordStatus::paused;
        return 0;
    }

    cout<<"Info: recording is not in progress <<  \n";
    return 1;
}

