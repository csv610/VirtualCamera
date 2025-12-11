#include "VirtualCamera.h"
#include <stdexcept>
#include <string>
#include <mach/mach_time.h>
#include "image_formats.h"
#include "libyuv.h"

VirtualCamera:: VirtualCamera()
{
   uint32_t width  = 1920;
   uint32_t height = 1080;
   double fps      = 30.0;
   uint32_t fourcc = libyuv::FOURCC_24BG;
   std::optional<std::string> device;
   init(width, height, fps, fourcc, device);
}

VirtualCamera:: VirtualCamera(uint32_t width, uint32_t height, double fps, uint32_t fourcc,
                              std::optional<std::string> dev) 
{
   init(width, height, fps, fourcc, dev);
}


void VirtualCamera:: init(uint32_t width, uint32_t height, double fps, uint32_t fourcc,
                              std::optional<std::string> device_) 
{
    NSString *dal_plugin_path = @"/Library/CoreMediaIO/Plug-Ins/DAL/obs-mac-virtualcam.plugin";
    NSFileManager *file_manager = [NSFileManager defaultManager];
    BOOL dal_plugin_installed = [file_manager fileExistsAtPath:dal_plugin_path];
    if (!dal_plugin_installed) {
        throw std::runtime_error(
            "OBS Virtual Camera is not installed in your system. "
            "Use the Virtual Camera function in OBS to trigger installation."
        );
    }

    if (device_.has_value() && device_ != device()) {
        throw std::invalid_argument(
            "This backend supports only the '" + device() + "' device."
        );
    }

    _frame_fourcc = libyuv::CanonicalFourCC(fourcc);
    _frame_width = width;
    _frame_height = height;
    _fps_num = fps * 1000;
    _fps_den = 1000;

    uint32_t out_frame_size = uyvy_frame_size(width, height);

    switch (_frame_fourcc) {
    case libyuv::FOURCC_RAW:
    case libyuv::FOURCC_24BG:
    case libyuv::FOURCC_J400:
        // RGB|BGR|GRAY -> ARGB -> UYVY
        _buffer_tmp.resize(argb_frame_size(width, height));
        _buffer_output.resize(out_frame_size);
        break;
    case libyuv::FOURCC_I420:
        // I420 -> UYVY
        _buffer_output.resize(out_frame_size);
        break;
    case libyuv::FOURCC_NV12:
        // NV12 -> I420 -> UYVY
        _buffer_tmp.resize(i420_frame_size(width, height));
        _buffer_output.resize(out_frame_size);
        break;
    case libyuv::FOURCC_YUY2:
        // YUYV -> I422 -> UYVY
        _buffer_tmp.resize(i422_frame_size(width, height));
        _buffer_output.resize(out_frame_size);
        break;
    case libyuv::FOURCC_UYVY:
        break;
    default:
        throw std::runtime_error("Unsupported image format.");
    }

    _mach_server = [[OBSDALMachServer alloc] init];
    BOOL started = [_mach_server run];
    if (!started) {
        throw std::runtime_error("virtual camera output could not be started");
    }
}

void VirtualCamera :: stop() 
{
    if (_mach_server == nil) {
        return;
    }

    [_mach_server stop];
//        [_mach_server dealloc];
    _mach_server = nil;

    // When the named server port is invalidated, the effect is not immediate.
    // Starting a new server immediately afterwards may then fail.
    // There doesn't seem to be an easy way to wait for the invalidation to finish.
    // As a work-around, we sleep for a short period and hope for the best.
    [NSThread sleepForTimeInterval:0.2f];
}

void VirtualCamera :: send(const uint8_t* frame) 
{
    if (_mach_server == nil) {
        return;
    }

    // We must handle port messages, and somehow our RunLoop isn't normally active.
    // Handle exactly one message. If no message is queued, return without blocking.
    NSRunLoop *run_loop = [NSRunLoop currentRunLoop];
    NSDate *now = [NSDate date];
    [run_loop runMode:NSDefaultRunLoopMode beforeDate:now];

    uint64_t timestamp = mach_absolute_time();

    uint8_t* tmp = _buffer_tmp.data();
    uint8_t* out_frame;

    switch (_frame_fourcc) {
    case libyuv::FOURCC_RAW:
        out_frame = _buffer_output.data();
        rgb_to_argb(frame, tmp, _frame_width, _frame_height);
        argb_to_uyvy(tmp, out_frame, _frame_width, _frame_height);
        break;
    case libyuv::FOURCC_24BG:
        out_frame = _buffer_output.data();
        bgr_to_argb(frame, tmp, _frame_width, _frame_height);
        argb_to_uyvy(tmp, out_frame, _frame_width, _frame_height);
        break;
    case libyuv::FOURCC_J400:
        out_frame = _buffer_output.data();
        gray_to_argb(frame, tmp, _frame_width, _frame_height);
        argb_to_uyvy(tmp, out_frame, _frame_width, _frame_height);
        break;
    case libyuv::FOURCC_I420:
        out_frame = _buffer_output.data();
        i420_to_uyvy(frame, out_frame, _frame_width, _frame_height);
        break;
    case libyuv::FOURCC_NV12:
        out_frame = _buffer_output.data();
        nv12_to_i420(frame, tmp, _frame_width, _frame_height);
        i420_to_uyvy(tmp, out_frame, _frame_width, _frame_height);
        break;
    case libyuv::FOURCC_YUY2:
        out_frame = _buffer_output.data();
        yuyv_to_i422(frame, tmp, _frame_width, _frame_height);
        i422_to_uyvy(tmp, out_frame, _frame_width, _frame_height);
        break;
    case libyuv::FOURCC_UYVY:
        out_frame = const_cast<uint8_t*>(frame);
        break;
    default:
        throw std::logic_error("not implemented");
    }

    CGFloat width = _frame_width;
    CGFloat height = _frame_height;

    [_mach_server sendFrameWithSize:NSMakeSize(width, height)
                  timestamp:timestamp
                  fpsNumerator:_fps_num
                  fpsDenominator:_fps_den
                  frameBytes:out_frame];
}

std::string VirtualCamera :: device() const
{
    // https://github.com/obsproject/obs-studio/blob/eb98505a2/plugins/mac-virtualcam/src/dal-plugin/OBSDALDevice.mm#L106
    return "OBS Virtual Camera";
}

uint32_t VirtualCamera :: native_fourcc() const {
    return libyuv::FOURCC_UYVY;
}
