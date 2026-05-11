#include "pipeline/encoder.h"

#include <stdexcept>

namespace ffmpeg_demo {

Encoder::Encoder(const Demuxer& demuxer, const Decoder& decoder, const PipelineLogger& logger)
    : demuxer_(demuxer),
      decoder_(decoder),
      logger_(logger),
      currentPacket_(MakePacket())
{
}

void Encoder::Open()
{
    const AVCodec* encoder = avcodec_find_encoder(AV_CODEC_ID_MPEG4);
    if (encoder == nullptr) {
        throw std::runtime_error("Could not find the MPEG4 encoder in this FFmpeg build.");
    }

    AVCodecContext* rawContext = avcodec_alloc_context3(encoder);
    if (rawContext == nullptr) {
        throw std::runtime_error("avcodec_alloc_context3 returned null for encoder.");
    }
    codecContext_.reset(rawContext);

    inputFrameRate_ = demuxer_.GuessFrameRate();

    codecContext_->codec_id = encoder->id;
    codecContext_->codec_type = AVMEDIA_TYPE_VIDEO;
    codecContext_->width = MakeEven(decoder_.Context().width);
    codecContext_->height = MakeEven(decoder_.Context().height);
    codecContext_->pix_fmt = AV_PIX_FMT_YUV420P;
    codecContext_->time_base = av_inv_q(inputFrameRate_);
    codecContext_->framerate = inputFrameRate_;
    codecContext_->bit_rate = 800000;
    codecContext_->gop_size = 12;
    codecContext_->max_b_frames = 0;

    ThrowIfError(avcodec_open2(codecContext_.get(), encoder, nullptr), "avcodec_open2 (encoder)");
}

void Encoder::EnableGlobalHeader()
{
    codecContext_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
}

void Encoder::LogOutputSummary() const
{
    logger_.LogMessage(
        "ENCODE",
        "OUT",
        "target elementary stream codec=" + CodecName(codecContext_->codec_id) +
            " size=" + std::to_string(codecContext_->width) + 'x' + std::to_string(codecContext_->height) +
            " pix_fmt=" + PixelFormatName(codecContext_->pix_fmt) +
            " time_base=" + std::to_string(codecContext_->time_base.num) + '/' + std::to_string(codecContext_->time_base.den));
}

void Encoder::SendFrame(const AVFrame& frame)
{
    logger_.LogFrame("ENCODE", "IN", frame, codecContext_->time_base);
    ThrowIfError(avcodec_send_frame(codecContext_.get(), &frame), "avcodec_send_frame");
}

bool Encoder::ReceivePacket()
{
    const int receiveResult = avcodec_receive_packet(codecContext_.get(), currentPacket_.get());
    if (receiveResult == AVERROR(EAGAIN) || receiveResult == AVERROR_EOF) {
        return false;
    }
    ThrowIfError(receiveResult, "avcodec_receive_packet (encoder)");

    logger_.LogPacket("ENCODE", "OUT", *currentPacket_, codecContext_->time_base);
    return true;
}

void Encoder::Flush()
{
    ThrowIfError(avcodec_send_frame(codecContext_.get(), nullptr), "avcodec_send_frame (flush encoder)");
}

void Encoder::ReleaseCurrentPacket()
{
    av_packet_unref(currentPacket_.get());
}

AVPacket& Encoder::CurrentPacket()
{
    return *currentPacket_;
}

const AVPacket& Encoder::CurrentPacket() const
{
    return *currentPacket_;
}

const AVCodecContext& Encoder::Context() const
{
    return *codecContext_;
}

}  // namespace ffmpeg_demo
