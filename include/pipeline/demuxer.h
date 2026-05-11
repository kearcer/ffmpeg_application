#ifndef _PIPELINE_DEMUXER_H_
#define _PIPELINE_DEMUXER_H_

#include <filesystem>
#include <string>

#include "pipeline/ffmpeg_helpers.h"
#include "pipeline/pipeline_logger.h"

namespace ffmpeg_demo {

// 负责从输入容器中读取视频压缩包，清晰展示解封装阶段的输入和输出。
class Demuxer {
public:
    Demuxer(std::filesystem::path inputPath, const PipelineLogger& logger);

    void Open();
    bool ReadNextVideoPacket();
    void ReleaseCurrentPacket();

    const AVPacket& CurrentPacket() const;
    const AVFormatContext& FormatContext() const;
    const AVStream& VideoStream() const;
    const AVCodecParameters& VideoCodecParameters() const;
    AVRational VideoTimeBase() const;
    AVRational GuessFrameRate() const;
    int VideoStreamIndex() const;
    const std::string& InputPathUtf8() const;

private:
    std::filesystem::path inputPath_{};
    std::string inputPathUtf8_{};
    const PipelineLogger& logger_;
    InputFormatContextPtr formatContext_{};
    AVPacketPtr currentPacket_{};
    int videoStreamIndex_{-1};
    bool announcedNonVideoSkip_{false};
};

}  // namespace ffmpeg_demo

#endif  // _PIPELINE_DEMUXER_H_
