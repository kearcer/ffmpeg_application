#ifndef _PIPELINE_FRAME_PREPROCESSOR_H_
#define _PIPELINE_FRAME_PREPROCESSOR_H_

#include "pipeline/encoder.h"

namespace ffmpeg_demo {

// 负责像素格式和尺寸转换，清晰展示预处理阶段的输入和输出。
class FramePreprocessor {
public:
    FramePreprocessor(const Demuxer& demuxer,
                      const Decoder& decoder,
                      const Encoder& encoder,
                      const PipelineLogger& logger);

    void Open();
    void Transform(const AVFrame& decodedFrame);

    const AVFrame& CurrentFrame() const;

private:
    const Demuxer& demuxer_;
    const Decoder& decoder_;
    const Encoder& encoder_;
    const PipelineLogger& logger_;
    SwsContextPtr swsContext_{};
    AVFramePtr currentFrame_{};
    int64_t nextEncoderPts_{0};
};

}  // namespace ffmpeg_demo

#endif  // _PIPELINE_FRAME_PREPROCESSOR_H_
