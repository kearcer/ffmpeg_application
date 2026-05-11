#ifndef _PIPELINE_VIDEO_TRANSCODE_PIPELINE_H_
#define _PIPELINE_VIDEO_TRANSCODE_PIPELINE_H_

#include <filesystem>
#include <memory>
#include <string_view>

#include "pipeline/demuxer.h"
#include "pipeline/decoder.h"
#include "pipeline/encoder.h"
#include "pipeline/frame_preprocessor.h"
#include "pipeline/muxer.h"
#include "pipeline/pipeline_logger.h"

namespace ffmpeg_demo {

// 串联解封装、解码、预处理、编码、封装五个阶段的总控类。
class VideoTranscodePipeline {
public:
    static void PrintUsage();
    void Run(const std::filesystem::path& inputPath, const std::filesystem::path& outputPath);

private:
    void ProcessPackets();
    void DrainDecodedFrames();
    void DrainEncodedPackets(std::string_view reason);

    PipelineLogger logger_{};
    std::unique_ptr<Demuxer> demuxer_{};
    std::unique_ptr<Decoder> decoder_{};
    std::unique_ptr<Encoder> encoder_{};
    std::unique_ptr<FramePreprocessor> preprocessor_{};
    std::unique_ptr<Muxer> muxer_{};
};

}  // namespace ffmpeg_demo

#endif  // _PIPELINE_VIDEO_TRANSCODE_PIPELINE_H_
