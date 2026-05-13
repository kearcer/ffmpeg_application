#include "pipeline/frame_preprocessor.h"

#include <stdexcept>

namespace ffmpeg_demo {

FramePreprocessor::FramePreprocessor(const Demuxer &demuxer, const Decoder &decoder, const Encoder &encoder,
                                     const PipelineLogger &logger)
    : mDemuxer(demuxer), mDecoder(decoder), mEncoder(encoder), mLogger(logger), mCurrentFramePtr(MakeFrame()) {}

void FramePreprocessor::Open() {
    mCurrentFramePtr->format = mEncoder.GetContext().pix_fmt;
    mCurrentFramePtr->width = mEncoder.GetContext().width;
    mCurrentFramePtr->height = mEncoder.GetContext().height;
    ThrowIfError(av_frame_get_buffer(mCurrentFramePtr.get(), 32), "av_frame_get_buffer");

    SwsContext *rawContext =
        sws_getContext(mDecoder.GetContext().width, mDecoder.GetContext().height, mDecoder.GetContext().pix_fmt,
                       mEncoder.GetContext().width, mEncoder.GetContext().height, mEncoder.GetContext().pix_fmt,
                       SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (rawContext == nullptr) {
        throw std::runtime_error("sws_getContext returned null.");
    }
    mSwsContextPtr.reset(rawContext);
}

void FramePreprocessor::Transform(const AVFrame &decodedFrame) {
    mLogger.LogFrame("PREPROCESS", "IN", decodedFrame, mDemuxer.GetVideoTimeBase());

    ThrowIfError(av_frame_make_writable(mCurrentFramePtr.get()), "av_frame_make_writable");

    const int32_t scaledHeight =
        sws_scale(mSwsContextPtr.get(), decodedFrame.data, decodedFrame.linesize, 0, mDecoder.GetContext().height,
                  mCurrentFramePtr->data, mCurrentFramePtr->linesize);
    if (scaledHeight <= 0) {
        throw std::runtime_error("sws_scale returned no output.");
    }

    const int64_t sourcePts =
        decodedFrame.best_effort_timestamp != AV_NOPTS_VALUE ? decodedFrame.best_effort_timestamp : decodedFrame.pts;
    if (sourcePts != AV_NOPTS_VALUE) {
        mCurrentFramePtr->pts = av_rescale_q(sourcePts, mDemuxer.GetVideoTimeBase(), mEncoder.GetContext().time_base);
    } else {
        mCurrentFramePtr->pts = mNextEncoderPts;
    }
    mNextEncoderPts = mCurrentFramePtr->pts + 1;

    mLogger.LogFrame("PREPROCESS", "OUT", *mCurrentFramePtr, mEncoder.GetContext().time_base);
}

const AVFrame &FramePreprocessor::GetCurrentFrame() const {
    return *mCurrentFramePtr;
}

} // namespace ffmpeg_demo
