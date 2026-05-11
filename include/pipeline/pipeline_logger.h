#ifndef _PIPELINE_PIPELINE_LOGGER_H_
#define _PIPELINE_PIPELINE_LOGGER_H_

#include <string_view>

#include "pipeline/ffmpeg_helpers.h"

namespace ffmpeg_demo {

// 负责统一打印五大阶段的日志，避免各模块重复拼接输出格式。
class PipelineLogger {
public:
    void LogSection(std::string_view title) const;
    void LogMessage(std::string_view stage, std::string_view direction, std::string_view message) const;
    void LogPacket(std::string_view stage, std::string_view direction, const AVPacket& packet, AVRational timeBase) const;
    void LogFrame(std::string_view stage, std::string_view direction, const AVFrame& frame, AVRational timeBase) const;
};

}  // namespace ffmpeg_demo

#endif  // _PIPELINE_PIPELINE_LOGGER_H_
