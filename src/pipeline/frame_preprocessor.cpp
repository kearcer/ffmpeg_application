#include "pipeline/frame_preprocessor.h"

#include <stdexcept>

namespace ffmpeg_demo {

FramePreprocessor::FramePreprocessor(const Demuxer& demuxer,
                                     const Decoder& decoder,
                                     const Encoder& encoder,
                                     const PipelineLogger& logger)
    : demuxer_(demuxer),
      decoder_(decoder),
      encoder_(encoder),
      logger_(logger),
      currentFrame_(MakeFrame())
{
}

void FramePreprocessor::Open()
{
    currentFrame_->format = encoder_.Context().pix_fmt;
    currentFrame_->width = encoder_.Context().width;
    currentFrame_->height = encoder_.Context().height;
    ThrowIfError(av_frame_get_buffer(currentFrame_.get(), 32), "av_frame_get_buffer");

    SwsContext* rawContext = sws_getContext(
        decoder_.Context().width,
        decoder_.Context().height,
        decoder_.Context().pix_fmt,
        encoder_.Context().width,
        encoder_.Context().height,
        encoder_.Context().pix_fmt,
        SWS_BILINEAR,
        nullptr,
        nullptr,
        nullptr);
    if (rawContext == nullptr) {
        throw std::runtime_error("sws_getContext returned null.");
    }
    swsContext_.reset(rawContext);
}

void FramePreprocessor::Transform(const AVFrame& decodedFrame)
{
    logger_.LogFrame("PREPROCESS", "IN", decodedFrame, demuxer_.VideoTimeBase());

    ThrowIfError(av_frame_make_writable(currentFrame_.get()), "av_frame_make_writable");

    const int scaledHeight = sws_scale(
        swsContext_.get(),
        decodedFrame.data,
        decodedFrame.linesize,
        0,
        decoder_.Context().height,
        currentFrame_->data,
        currentFrame_->linesize);
    if (scaledHeight <= 0) {
        throw std::runtime_error("sws_scale returned no output.");
    }

    const int64_t sourcePts = decodedFrame.best_effort_timestamp != AV_NOPTS_VALUE
        ? decodedFrame.best_effort_timestamp
        : decodedFrame.pts;
    if (sourcePts != AV_NOPTS_VALUE) {
        currentFrame_->pts = av_rescale_q(sourcePts, demuxer_.VideoTimeBase(), encoder_.Context().time_base);
    }
    else {
        currentFrame_->pts = nextEncoderPts_;
    }
    nextEncoderPts_ = currentFrame_->pts + 1;

    logger_.LogFrame("PREPROCESS", "OUT", *currentFrame_, encoder_.Context().time_base);
}

const AVFrame& FramePreprocessor::CurrentFrame() const
{
    return *currentFrame_;
}

}  // namespace ffmpeg_demo
