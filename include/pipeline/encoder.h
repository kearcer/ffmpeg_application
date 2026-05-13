#ifndef _PIPELINE_ENCODER_H_
#define _PIPELINE_ENCODER_H_

#include "pipeline/decoder.h"

namespace ffmpeg_demo {

// 负责把预处理后的原始帧编码成目标码流。
class Encoder {
public:
    Encoder(const Demuxer &demuxer, const Decoder &decoder, const PipelineLogger &logger);

    void Open();
    void EnableGlobalHeader();
    void LogOutputSummary() const;
    void SendFrame(const AVFrame &frame);
    bool ReceivePacket();
    void Flush();
    void ReleaseCurrentPacket();

    AVPacket &GetCurrentPacket();
    const AVPacket &GetCurrentPacket() const;
    const AVCodecContext &GetContext() const;

private:
    const Demuxer &mDemuxer;
    const Decoder &mDecoder;
    const PipelineLogger &mLogger;
    CodecContextPtr mCodecContextPtr{};
    AVPacketPtr mCurrentPacketPtr{};
    AVRational mInputFrameRate{25, 1};
};

} // namespace ffmpeg_demo

#endif // _PIPELINE_ENCODER_H_
