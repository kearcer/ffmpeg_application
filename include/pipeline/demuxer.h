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
    Demuxer(std::filesystem::path inputPath, const PipelineLogger &logger);

    void Open();
    bool ReadNextVideoPacket();
    void ReleaseCurrentPacket();

    const AVPacket &GetCurrentPacket() const;
    const AVFormatContext &GetFormatContext() const;
    const AVStream &GetVideoStream() const;
    const AVCodecParameters &GetVideoCodecParameters() const;
    AVRational GetVideoTimeBase() const;
    AVRational GuessFrameRate() const;
    int32_t GetVideoStreamIndex() const;
    const std::string &GetInputPathUTF8() const;

private:
    std::filesystem::path mInputPath{};
    std::string mInputPathUTF8{};
    const PipelineLogger &mLogger;
    InputFormatContextPtr mFormatContextPtr{};
    AVPacketPtr mCurrentPacketPtr{};
    int32_t mVideoStreamIndex{-1};
    bool mHasLoggedNonVideoSkip{false};
};

} // namespace ffmpeg_demo

#endif // _PIPELINE_DEMUXER_H_
