// (C)2021 Jannik Vogel
//
//  Permission is hereby granted, free of charge, to any person obtaining a
//  copy of this software and associated documentation files (the "Software"),
//  to deal in the Software without restriction, including without limitation
//  the rights to use, copy, modify, merge, publish, distribute, sublicense,
//  and/or sell copies of the Software, and to permit persons to whom the
//  Software is furnished to do so, subject to the following conditions:
//
//  The above copyright notice and this permission notice shall be included in
//  all copies or substantial portions of the Software.
//
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
//  OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
//  FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//  DEALINGS IN THE SOFTWARE.

#pragma once

#include <optional>
#include <vector>
#include "server/OBSDALMachServer.h"
#include "libyuv.h"

class VirtualCamera 
{
  public:
    VirtualCamera();
    VirtualCamera(uint32_t width, uint32_t height, double fps, uint32_t fourcc,
                  std::optional<std::string> device_);

    std::string device() const;
    uint32_t native_fourcc() const;

    void send(const uint8_t* frame);
    void stop();

  private:
    OBSDALMachServer* _mach_server = nil;
    uint32_t _frame_width;
    uint32_t _frame_height;
    uint32_t _frame_fourcc;
    uint32_t _fps_num;
    uint32_t _fps_den;
    std::vector<uint8_t> _buffer_tmp;
    std::vector<uint8_t> _buffer_output;
    void init(uint32_t width, uint32_t height, double fps, uint32_t fourcc,
                  std::optional<std::string> device_);
};
