#include "pipeline/pipeline_logger.h"

#include <iostream>
#include <string>

namespace ffmpeg_demo {

void PipelineLogger::LogSection(const std::string_view title) const
{
    std::cout << "\n========== " << title << " ==========\n";
}

void PipelineLogger::LogMessage(const std::string_view stage,
                                const std::string_view direction,
                                const std::string_view message) const
{
    std::cout << '[' << stage << ' ' << direction << "] " << message << '\n';
}

void PipelineLogger::LogPacket(const std::string_view stage,
                               const std::string_view direction,
                               const AVPacket& packet,
                               const AVRational timeBase) const
{
    std::cout << '[' << stage << ' ' << direction << "] packet"
              << " stream=" << packet.stream_index
              << " pts=" << TimestampToString(packet.pts, timeBase)
              << " dts=" << TimestampToString(packet.dts, timeBase)
              << " duration=" << TimestampToString(packet.duration, timeBase)
              << " size=" << packet.size
              << " flags=" << packet.flags
              << '\n';
}

void PipelineLogger::LogFrame(const std::string_view stage,
                              const std::string_view direction,
                              const AVFrame& frame,
                              const AVRational timeBase) const
{
    const bool isKeyFrame = (frame.flags & AV_FRAME_FLAG_KEY) != 0;

    std::cout << '[' << stage << ' ' << direction << "] frame"
              << " pts=" << TimestampToString(frame.pts, timeBase)
              << " best_effort_pts=" << TimestampToString(frame.best_effort_timestamp, timeBase)
              << " size=" << frame.width << 'x' << frame.height
              << " format=" << PixelFormatName(static_cast<AVPixelFormat>(frame.format))
              << " key_frame=" << isKeyFrame
              << '\n';
}

}  // namespace ffmpeg_demo
