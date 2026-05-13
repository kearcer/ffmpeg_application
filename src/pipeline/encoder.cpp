#include "pipeline/encoder.h"

#include <stdexcept>

namespace ffmpeg_demo {

Encoder::Encoder(const Demuxer &demuxer, const Decoder &decoder, const PipelineLogger &logger)
    : mDemuxer(demuxer), mDecoder(decoder), mLogger(logger), mCurrentPacketPtr(MakePacket()) {}

void Encoder::Open() {
    const AVCodec *encoder = avcodec_find_encoder(AV_CODEC_ID_MPEG4);
    if (encoder == nullptr) {
        throw std::runtime_error("Could not find the MPEG4 encoder in this FFmpeg build.");
    }

    AVCodecContext *rawContext = avcodec_alloc_context3(encoder);
    if (rawContext == nullptr) {
        throw std::runtime_error("avcodec_alloc_context3 returned null for encoder.");
    }
    mCodecContextPtr.reset(rawContext);

    mInputFrameRate = mDemuxer.GuessFrameRate();

    mCodecContextPtr->codec_id = encoder->id;
    mCodecContextPtr->codec_type = AVMEDIA_TYPE_VIDEO;
    mCodecContextPtr->width = MakeEven(mDecoder.GetContext().width);
    mCodecContextPtr->height = MakeEven(mDecoder.GetContext().height);
    mCodecContextPtr->pix_fmt = AV_PIX_FMT_YUV420P;
    mCodecContextPtr->time_base = av_inv_q(mInputFrameRate);
    mCodecContextPtr->framerate = mInputFrameRate;
    mCodecContextPtr->bit_rate = 800000;
    mCodecContextPtr->gop_size = 12;
    mCodecContextPtr->max_b_frames = 0;

    ThrowIfError(avcodec_open2(mCodecContextPtr.get(), encoder, nullptr), "avcodec_open2 (encoder)");
}

void Encoder::EnableGlobalHeader() {
    mCodecContextPtr->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
}

void Encoder::LogOutputSummary() const {
    mLogger.LogMessage("ENCODE", "OUT",
                       "target elementary stream codec=" + GetCodecName(mCodecContextPtr->codec_id) + " size=" +
                           std::to_string(mCodecContextPtr->width) + 'x' + std::to_string(mCodecContextPtr->height) +
                           " pix_fmt=" + GetPixelFormatName(mCodecContextPtr->pix_fmt) +
                           " time_base=" + std::to_string(mCodecContextPtr->time_base.num) + '/' +
                           std::to_string(mCodecContextPtr->time_base.den));
}

void Encoder::SendFrame(const AVFrame &frame) {
    mLogger.LogFrame("ENCODE", "IN", frame, mCodecContextPtr->time_base);
    ThrowIfError(avcodec_send_frame(mCodecContextPtr.get(), &frame), "avcodec_send_frame");
}

bool Encoder::ReceivePacket() {
    const int32_t receiveResult = avcodec_receive_packet(mCodecContextPtr.get(), mCurrentPacketPtr.get());
    if (receiveResult == AVERROR(EAGAIN) || receiveResult == AVERROR_EOF) {
        return false;
    }
    ThrowIfError(receiveResult, "avcodec_receive_packet (encoder)");

    mLogger.LogPacket("ENCODE", "OUT", *mCurrentPacketPtr, mCodecContextPtr->time_base);
    return true;
}

void Encoder::Flush() {
    ThrowIfError(avcodec_send_frame(mCodecContextPtr.get(), nullptr), "avcodec_send_frame (flush encoder)");
}

void Encoder::ReleaseCurrentPacket() {
    av_packet_unref(mCurrentPacketPtr.get());
}

AVPacket &Encoder::GetCurrentPacket() {
    return *mCurrentPacketPtr;
}

const AVPacket &Encoder::GetCurrentPacket() const {
    return *mCurrentPacketPtr;
}

const AVCodecContext &Encoder::GetContext() const {
    return *mCodecContextPtr;
}

} // namespace ffmpeg_demo
