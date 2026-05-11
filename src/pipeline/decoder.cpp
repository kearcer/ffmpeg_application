#include "pipeline/decoder.h"

#include <stdexcept>

namespace ffmpeg_demo {

Decoder::Decoder(const Demuxer& demuxer, const PipelineLogger& logger)
    : demuxer_(demuxer),
      logger_(logger),
      currentFrame_(MakeFrame())
{
}

void Decoder::Open()
{
    const AVCodec* decoder = avcodec_find_decoder(demuxer_.VideoCodecParameters().codec_id);
    if (decoder == nullptr) {
        throw std::runtime_error("Could not find a decoder for the input video stream.");
    }

    AVCodecContext* rawContext = avcodec_alloc_context3(decoder);
    if (rawContext == nullptr) {
        throw std::runtime_error("avcodec_alloc_context3 returned null for decoder.");
    }
    codecContext_.reset(rawContext);

    ThrowIfError(avcodec_parameters_to_context(codecContext_.get(), &demuxer_.VideoCodecParameters()), "avcodec_parameters_to_context (decoder)");
    ThrowIfError(avcodec_open2(codecContext_.get(), decoder, nullptr), "avcodec_open2 (decoder)");
}

void Decoder::LogInputSummary() const
{
    logger_.LogMessage(
        "DECODE",
        "IN",
        "elementary video stream codec=" + CodecName(demuxer_.VideoCodecParameters().codec_id) +
            " size=" + std::to_string(codecContext_->width) + 'x' + std::to_string(codecContext_->height) +
            " pix_fmt=" + PixelFormatName(codecContext_->pix_fmt) +
            " time_base=" + std::to_string(demuxer_.VideoTimeBase().num) + '/' + std::to_string(demuxer_.VideoTimeBase().den));
}

void Decoder::SendPacket(const AVPacket& packet)
{
    logger_.LogPacket("DECODE", "IN", packet, demuxer_.VideoTimeBase());
    ThrowIfError(avcodec_send_packet(codecContext_.get(), &packet), "avcodec_send_packet");
}

bool Decoder::ReceiveFrame()
{
    const int receiveResult = avcodec_receive_frame(codecContext_.get(), currentFrame_.get());
    if (receiveResult == AVERROR(EAGAIN) || receiveResult == AVERROR_EOF) {
        return false;
    }
    ThrowIfError(receiveResult, "avcodec_receive_frame (decoder)");

    logger_.LogFrame("DECODE", "OUT", *currentFrame_, demuxer_.VideoTimeBase());
    return true;
}

void Decoder::Flush()
{
    ThrowIfError(avcodec_send_packet(codecContext_.get(), nullptr), "avcodec_send_packet (flush decoder)");
}

void Decoder::ReleaseCurrentFrame()
{
    av_frame_unref(currentFrame_.get());
}

const AVFrame& Decoder::CurrentFrame() const
{
    return *currentFrame_;
}

const AVCodecContext& Decoder::Context() const
{
    return *codecContext_;
}

}  // namespace ffmpeg_demo
