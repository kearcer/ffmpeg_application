#ifndef _PIPELINE_FRAME_PREPROCESSOR_H_
#define _PIPELINE_FRAME_PREPROCESSOR_H_

#include "pipeline/encoder.h"

namespace ffmpeg_demo {

// 负责像素格式和尺寸转换，清晰展示预处理阶段的输入和输出。
class FramePreprocessor {
public:
    FramePreprocessor(const Demuxer &demuxer, const Decoder &decoder, const Encoder &encoder,
                      const PipelineLogger &logger);

    void Open();
    void Transform(const AVFrame &decodedFrame);

    const AVFrame &GetCurrentFrame() const;

private:
    const Demuxer &mDemuxer;
    const Decoder &mDecoder;
    const Encoder &mEncoder;
    const PipelineLogger &mLogger;
    SwsContextPtr mSwsContextPtr{};
    AVFramePtr mCurrentFramePtr{};
    int64_t mNextEncoderPts{0};
};

} // namespace ffmpeg_demo

#endif // _PIPELINE_FRAME_PREPROCESSOR_H_
