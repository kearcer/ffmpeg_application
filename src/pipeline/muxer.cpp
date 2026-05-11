#include "pipeline/muxer.h"

#include <stdexcept>

namespace ffmpeg_demo {

Muxer::Muxer(std::filesystem::path outputPath, Encoder& encoder, const PipelineLogger& logger)
    : outputPath_(std::move(outputPath)),
      encoder_(encoder),
      logger_(logger)
{
}

void Muxer::Open()
{
    outputPathUtf8_ = WideToUtf8(outputPath_.wstring());

    AVFormatContext* rawContext = nullptr;
    ThrowIfError(avformat_alloc_output_context2(&rawContext, nullptr, nullptr, outputPathUtf8_.c_str()), "avformat_alloc_output_context2");
    formatContext_.reset(rawContext);

    outputVideoStream_ = avformat_new_stream(formatContext_.get(), nullptr);
    if (outputVideoStream_ == nullptr) {
        throw std::runtime_error("avformat_new_stream returned null.");
    }

    if (formatContext_->oformat->flags & AVFMT_GLOBALHEADER) {
        encoder_.EnableGlobalHeader();
    }

    ThrowIfError(avcodec_parameters_from_context(outputVideoStream_->codecpar, &encoder_.Context()), "avcodec_parameters_from_context");
    outputVideoStream_->time_base = encoder_.Context().time_base;
    outputVideoStream_->avg_frame_rate = encoder_.Context().framerate;

    logger_.LogMessage("MUX", "OUT", "target container file: " + outputPathUtf8_);

    if (!(formatContext_->oformat->flags & AVFMT_NOFILE)) {
        ThrowIfError(avio_open(&formatContext_->pb, outputPathUtf8_.c_str(), AVIO_FLAG_WRITE), "avio_open");
    }
    ThrowIfError(avformat_write_header(formatContext_.get(), nullptr), "avformat_write_header");
}

void Muxer::WritePacket(AVPacket& packet, const std::string_view reason)
{
    av_packet_rescale_ts(&packet, encoder_.Context().time_base, outputVideoStream_->time_base);
    packet.stream_index = outputVideoStream_->index;

    logger_.LogPacket("MUX", "IN", packet, outputVideoStream_->time_base);
    ThrowIfError(av_interleaved_write_frame(formatContext_.get(), &packet), "av_interleaved_write_frame");
    logger_.LogMessage("MUX", "OUT", std::string("wrote packet to container because: ") + std::string(reason));
}

void Muxer::WriteTrailer()
{
    ThrowIfError(av_write_trailer(formatContext_.get()), "av_write_trailer");
}

const AVStream& Muxer::VideoStream() const
{
    return *outputVideoStream_;
}

const std::string& Muxer::OutputPathUtf8() const
{
    return outputPathUtf8_;
}

}  // namespace ffmpeg_demo
