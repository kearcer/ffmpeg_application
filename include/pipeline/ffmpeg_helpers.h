#ifndef _PIPELINE_FFMPEG_HELPERS_H_
#define _PIPELINE_FFMPEG_HELPERS_H_

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libavutil/pixdesc.h>
#include <libavutil/rational.h>
#include <libswscale/swscale.h>
}

namespace ffmpeg_demo {

void EnableUtf8Console();
std::string WideToUtf8(const std::wstring& value);
std::string FormatFfmpegError(int errorCode);
void ThrowIfError(int errorCode, std::string_view action);
std::string PixelFormatName(AVPixelFormat pixelFormat);
std::string CodecName(AVCodecID codecId);
std::string TimestampToString(int64_t value, AVRational timeBase);
int MakeEven(int value);

struct InputFormatContextDeleter {
    void operator()(AVFormatContext* context) const;
};

struct OutputFormatContextDeleter {
    void operator()(AVFormatContext* context) const;
};

struct CodecContextDeleter {
    void operator()(AVCodecContext* context) const;
};

struct FrameDeleter {
    void operator()(AVFrame* frame) const;
};

struct PacketDeleter {
    void operator()(AVPacket* packet) const;
};

struct SwsContextDeleter {
    void operator()(SwsContext* context) const;
};

using InputFormatContextPtr = std::unique_ptr<AVFormatContext, InputFormatContextDeleter>;
using OutputFormatContextPtr = std::unique_ptr<AVFormatContext, OutputFormatContextDeleter>;
using CodecContextPtr = std::unique_ptr<AVCodecContext, CodecContextDeleter>;
using AVFramePtr = std::unique_ptr<AVFrame, FrameDeleter>;
using AVPacketPtr = std::unique_ptr<AVPacket, PacketDeleter>;
using SwsContextPtr = std::unique_ptr<SwsContext, SwsContextDeleter>;

AVFramePtr MakeFrame();
AVPacketPtr MakePacket();

}  // namespace ffmpeg_demo

#endif  // _PIPELINE_FFMPEG_HELPERS_H_
