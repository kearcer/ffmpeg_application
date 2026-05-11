#include "pipeline/ffmpeg_helpers.h"

#include <windows.h>

#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace ffmpeg_demo {

void EnableUtf8Console()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

std::string WideToUtf8(const std::wstring& value)
{
    if (value.empty()) {
        return {};
    }

    const int requiredSize = WideCharToMultiByte(
        CP_UTF8,
        0,
        value.c_str(),
        static_cast<int>(value.size()),
        nullptr,
        0,
        nullptr,
        nullptr);
    if (requiredSize <= 0) {
        throw std::runtime_error("WideCharToMultiByte failed while converting a path to UTF-8.");
    }

    std::string result(requiredSize, '\0');
    const int written = WideCharToMultiByte(
        CP_UTF8,
        0,
        value.c_str(),
        static_cast<int>(value.size()),
        result.data(),
        requiredSize,
        nullptr,
        nullptr);
    if (written != requiredSize) {
        throw std::runtime_error("WideCharToMultiByte returned an unexpected size.");
    }

    return result;
}

std::string FormatFfmpegError(const int errorCode)
{
    char buffer[AV_ERROR_MAX_STRING_SIZE] = {};
    av_make_error_string(buffer, sizeof(buffer), errorCode);
    return std::string(buffer);
}

void ThrowIfError(const int errorCode, const std::string_view action)
{
    if (errorCode < 0) {
        throw std::runtime_error(std::string(action) + " failed: " + FormatFfmpegError(errorCode));
    }
}

std::string PixelFormatName(const AVPixelFormat pixelFormat)
{
    const char* name = av_get_pix_fmt_name(pixelFormat);
    return name != nullptr ? std::string(name) : std::string("unknown");
}

std::string CodecName(const AVCodecID codecId)
{
    const AVCodecDescriptor* descriptor = avcodec_descriptor_get(codecId);
    return descriptor != nullptr ? std::string(descriptor->name) : std::string("unknown");
}

std::string TimestampToString(const int64_t value, const AVRational timeBase)
{
    if (value == AV_NOPTS_VALUE) {
        return "NOPTS";
    }

    std::ostringstream stream;
    stream << value << " (" << std::fixed << std::setprecision(3)
           << (value * av_q2d(timeBase)) << "s)";
    return stream.str();
}

int MakeEven(const int value)
{
    return (value % 2 == 0) ? value : value - 1;
}

void InputFormatContextDeleter::operator()(AVFormatContext* context) const
{
    if (context != nullptr) {
        avformat_close_input(&context);
    }
}

void OutputFormatContextDeleter::operator()(AVFormatContext* context) const
{
    if (context == nullptr) {
        return;
    }

    if (!(context->oformat->flags & AVFMT_NOFILE) && context->pb != nullptr) {
        avio_closep(&context->pb);
    }
    avformat_free_context(context);
}

void CodecContextDeleter::operator()(AVCodecContext* context) const
{
    if (context != nullptr) {
        avcodec_free_context(&context);
    }
}

void FrameDeleter::operator()(AVFrame* frame) const
{
    if (frame != nullptr) {
        av_frame_free(&frame);
    }
}

void PacketDeleter::operator()(AVPacket* packet) const
{
    if (packet != nullptr) {
        av_packet_free(&packet);
    }
}

void SwsContextDeleter::operator()(SwsContext* context) const
{
    if (context != nullptr) {
        sws_freeContext(context);
    }
}

AVFramePtr MakeFrame()
{
    AVFrame* frame = av_frame_alloc();
    if (frame == nullptr) {
        throw std::runtime_error("av_frame_alloc returned null.");
    }
    return AVFramePtr(frame);
}

AVPacketPtr MakePacket()
{
    AVPacket* packet = av_packet_alloc();
    if (packet == nullptr) {
        throw std::runtime_error("av_packet_alloc returned null.");
    }
    return AVPacketPtr(packet);
}

}  // namespace ffmpeg_demo
