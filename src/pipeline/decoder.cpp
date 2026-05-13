#include "pipeline/decoder.h"

#include <stdexcept>

namespace ffmpeg_demo {

Decoder::Decoder(const Demuxer &demuxer, const PipelineLogger &logger)
    : mDemuxer(demuxer), mLogger(logger), mCurrentFramePtr(MakeFrame()) {}

void Decoder::Open() {
    const AVCodec *decoder = avcodec_find_decoder(mDemuxer.GetVideoCodecParameters().codec_id);
    if (decoder == nullptr) {
        throw std::runtime_error("Could not find a decoder for the input video stream.");
    }

    AVCodecContext *rawContext = avcodec_alloc_context3(decoder);
    if (rawContext == nullptr) {
        throw std::runtime_error("avcodec_alloc_context3 returned null for decoder.");
    }
    mCodecContextPtr.reset(rawContext);

    ThrowIfError(avcodec_parameters_to_context(mCodecContextPtr.get(), &mDemuxer.GetVideoCodecParameters()),
                 "avcodec_parameters_to_context (decoder)");
    ThrowIfError(avcodec_open2(mCodecContextPtr.get(), decoder, nullptr), "avcodec_open2 (decoder)");
}

void Decoder::LogInputSummary() const {
    mLogger.LogMessage("DECODE", "IN",
                       "elementary video stream codec=" + GetCodecName(mDemuxer.GetVideoCodecParameters().codec_id) +
                           " size=" + std::to_string(mCodecContextPtr->width) + 'x' +
                           std::to_string(mCodecContextPtr->height) +
                           " pix_fmt=" + GetPixelFormatName(mCodecContextPtr->pix_fmt) +
                           " time_base=" + std::to_string(mDemuxer.GetVideoTimeBase().num) + '/' +
                           std::to_string(mDemuxer.GetVideoTimeBase().den));
}

void Decoder::SendPacket(const AVPacket &packet) {
    mLogger.LogPacket("DECODE", "IN", packet, mDemuxer.GetVideoTimeBase());
    ThrowIfError(avcodec_send_packet(mCodecContextPtr.get(), &packet), "avcodec_send_packet");
}

bool Decoder::ReceiveFrame() {
    const int32_t receiveResult = avcodec_receive_frame(mCodecContextPtr.get(), mCurrentFramePtr.get());
    if (receiveResult == AVERROR(EAGAIN) || receiveResult == AVERROR_EOF) {
        return false;
    }
    ThrowIfError(receiveResult, "avcodec_receive_frame (decoder)");

    mLogger.LogFrame("DECODE", "OUT", *mCurrentFramePtr, mDemuxer.GetVideoTimeBase());
    return true;
}

void Decoder::Flush() {
    ThrowIfError(avcodec_send_packet(mCodecContextPtr.get(), nullptr), "avcodec_send_packet (flush decoder)");
}

void Decoder::ReleaseCurrentFrame() {
    av_frame_unref(mCurrentFramePtr.get());
}

const AVFrame &Decoder::GetCurrentFrame() const {
    return *mCurrentFramePtr;
}

const AVCodecContext &Decoder::GetContext() const {
    return *mCodecContextPtr;
}

} // namespace ffmpeg_demo
