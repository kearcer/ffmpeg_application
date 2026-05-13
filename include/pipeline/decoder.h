#ifndef _PIPELINE_DECODER_H_
#define _PIPELINE_DECODER_H_

#include "pipeline/demuxer.h"

namespace ffmpeg_demo {

// 负责把解封装得到的压缩包送入解码器，并输出原始视频帧。
class Decoder {
public:
    Decoder(const Demuxer &demuxer, const PipelineLogger &logger);

    void Open();
    void LogInputSummary() const;
    void SendPacket(const AVPacket &packet);
    bool ReceiveFrame();
    void Flush();
    void ReleaseCurrentFrame();

    const AVFrame &GetCurrentFrame() const;
    const AVCodecContext &GetContext() const;

private:
    const Demuxer &mDemuxer;
    const PipelineLogger &mLogger;
    CodecContextPtr mCodecContextPtr{};
    AVFramePtr mCurrentFramePtr{};
};

} // namespace ffmpeg_demo

#endif // _PIPELINE_DECODER_H_
