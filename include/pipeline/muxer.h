#ifndef _PIPELINE_MUXER_H_
#define _PIPELINE_MUXER_H_

#include <filesystem>
#include <string>
#include <string_view>

#include "pipeline/encoder.h"

namespace ffmpeg_demo {

// 负责把编码器产出的压缩包写入目标容器文件。
class Muxer {
public:
    Muxer(std::filesystem::path outputPath, Encoder& encoder, const PipelineLogger& logger);

    void Open();
    void WritePacket(AVPacket& packet, std::string_view reason);
    void WriteTrailer();

    const AVStream& VideoStream() const;
    const std::string& OutputPathUtf8() const;

private:
    std::filesystem::path outputPath_{};
    std::string outputPathUtf8_{};
    Encoder& encoder_;
    const PipelineLogger& logger_;
    OutputFormatContextPtr formatContext_{};
    AVStream* outputVideoStream_{nullptr};
};

}  // namespace ffmpeg_demo

#endif  // _PIPELINE_MUXER_H_
