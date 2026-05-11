#include "pipeline/video_transcode_pipeline.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace ffmpeg_demo {

void VideoTranscodePipeline::PrintUsage()
{
    std::cout << "FFmpeg Pipeline Demo\n\n"
              << "用法:\n"
              << "  ffmpeg_pipeline_demo <输入文件> <输出文件>\n\n"
              << "示例:\n"
              << "  ffmpeg_pipeline_demo media\\input.mp4 media\\pipeline_output.mp4\n\n"
              << "这个示例专门用于学习 FFmpeg API 的完整视频转码流水线：\n"
              << "  1) 解封装输入/输出\n"
              << "  2) 解码输入/输出\n"
              << "  3) 预处理输入/输出\n"
              << "  4) 编码输入/输出\n"
              << "  5) 封装输入/输出\n";
}

void VideoTranscodePipeline::Run(const std::filesystem::path& inputPath, const std::filesystem::path& outputPath)
{
    if (!std::filesystem::exists(inputPath)) {
        throw std::runtime_error("Input file does not exist.");
    }

    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(outputPath.parent_path());
    }

    logger_.LogSection("OPEN INPUT / DEMUX SETUP");
    demuxer_ = std::make_unique<Demuxer>(inputPath, logger_);
    demuxer_->Open();

    decoder_ = std::make_unique<Decoder>(*demuxer_, logger_);
    decoder_->Open();

    logger_.LogSection("ENCODER / MUXER SETUP");
    decoder_->LogInputSummary();

    encoder_ = std::make_unique<Encoder>(*demuxer_, *decoder_, logger_);
    encoder_->Open();
    encoder_->LogOutputSummary();

    muxer_ = std::make_unique<Muxer>(outputPath, *encoder_, logger_);
    muxer_->Open();

    logger_.LogSection("ALLOCATE WORK BUFFERS");
    preprocessor_ = std::make_unique<FramePreprocessor>(*demuxer_, *decoder_, *encoder_, logger_);
    preprocessor_->Open();

    logger_.LogSection("TRANSCODE LOOP");
    ProcessPackets();

    logger_.LogSection("FLUSH DECODER");
    decoder_->Flush();
    DrainDecodedFrames();

    logger_.LogSection("FLUSH ENCODER");
    encoder_->Flush();
    DrainEncodedPackets("encoder flush");

    logger_.LogSection("WRITE TRAILER");
    muxer_->WriteTrailer();
    logger_.LogMessage("MUX", "OUT", "trailer written. Finished file: " + muxer_->OutputPathUtf8());
}

void VideoTranscodePipeline::ProcessPackets()
{
    while (demuxer_->ReadNextVideoPacket()) {
        decoder_->SendPacket(demuxer_->CurrentPacket());
        demuxer_->ReleaseCurrentPacket();
        DrainDecodedFrames();
    }

    logger_.LogMessage("DEMUX", "OUT", "end of input container reached.");
}

void VideoTranscodePipeline::DrainDecodedFrames()
{
    while (decoder_->ReceiveFrame()) {
        preprocessor_->Transform(decoder_->CurrentFrame());
        encoder_->SendFrame(preprocessor_->CurrentFrame());
        DrainEncodedPackets("a preprocessed frame reached the encoder");
        decoder_->ReleaseCurrentFrame();
    }
}

void VideoTranscodePipeline::DrainEncodedPackets(const std::string_view reason)
{
    while (encoder_->ReceivePacket()) {
        muxer_->WritePacket(encoder_->CurrentPacket(), reason);
        encoder_->ReleaseCurrentPacket();
    }
}

}  // namespace ffmpeg_demo
