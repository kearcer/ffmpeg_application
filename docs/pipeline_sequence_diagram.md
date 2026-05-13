# FFmpeg API 转码流水线时序图

这份图对应当前项目里的 API 示例程序：

- 入口：[src/pipeline_demo.cpp](../src/pipeline_demo.cpp)
- 总控类：[include/pipeline/video_transcode_pipeline.h](../include/pipeline/video_transcode_pipeline.h)
- 主要实现：[src/pipeline/video_transcode_pipeline.cpp](../src/pipeline/video_transcode_pipeline.cpp)

如果你用支持 Mermaid 的 Markdown 预览器打开本文件，可以直接看到图形化时序图。

## 参与者说明

- `User`：命令行调用者
- `pipeline_demo`：程序入口
- `VideoTranscodePipeline`：总控，负责组织五个阶段
- `Demuxer`：从输入容器读取视频包 `AVPacket`
- `Decoder`：把压缩包解码成原始帧 `AVFrame`
- `FramePreprocessor`：做像素格式/尺寸转换，并重建编码时间戳
- `Encoder`：把预处理后的帧编码成目标压缩包
- `Muxer`：把编码包写入输出容器

## 时序图

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Entry as pipeline_demo
    participant Pipeline as VideoTranscodePipeline
    participant Demuxer
    participant Decoder
    participant Preprocess as FramePreprocessor
    participant Encoder
    participant Muxer

    User->>Entry: 运行 ffmpeg_pipeline_demo input output
    Entry->>Pipeline: Run(inputPath, outputPath)

    rect rgb(245, 247, 250)
        Note over Pipeline,Muxer: 初始化阶段
        Pipeline->>Demuxer: Open()
        Demuxer-->>Pipeline: 打开输入容器 + 找到视频流

        Pipeline->>Decoder: Open()
        Decoder-->>Pipeline: 创建并打开解码器

        Pipeline->>Decoder: LogInputSummary()

        Pipeline->>Encoder: Open()
        Encoder-->>Pipeline: 创建并打开 MPEG4 编码器
        Pipeline->>Encoder: LogOutputSummary()

        Pipeline->>Muxer: Open()
        Muxer-->>Pipeline: 创建输出容器 + 写 header

        Pipeline->>Preprocess: Open()
        Preprocess-->>Pipeline: 分配目标帧缓冲 + 初始化 swscale
    end

    rect rgb(240, 255, 244)
        Note over Pipeline,Muxer: 主转码循环
        loop while Demuxer.ReadNextVideoPacket()
            Pipeline->>Demuxer: ReadNextVideoPacket()
            alt 读到非视频流
                Demuxer-->>Demuxer: 跳过并继续读取
            else 读到视频包
                Demuxer-->>Pipeline: 当前 AVPacket 就绪
                Pipeline->>Decoder: SendPacket(CurrentPacket)
                Pipeline->>Demuxer: ReleaseCurrentPacket()

                loop while Decoder.ReceiveFrame()
                    Pipeline->>Decoder: ReceiveFrame()
                    Decoder-->>Pipeline: 当前 AVFrame 就绪

                    Pipeline->>Preprocess: Transform(CurrentFrame)
                    Preprocess-->>Pipeline: 输出目标格式 AVFrame

                    Pipeline->>Encoder: SendFrame(CurrentFrame)

                    loop while Encoder.ReceivePacket()
                        Pipeline->>Encoder: ReceivePacket()
                        Encoder-->>Pipeline: 当前编码包就绪
                        Pipeline->>Muxer: WritePacket(CurrentPacket, reason)
                        Muxer-->>Pipeline: 包已写入输出容器
                        Pipeline->>Encoder: ReleaseCurrentPacket()
                    end

                    Pipeline->>Decoder: ReleaseCurrentFrame()
                end
            end
        end
        Demuxer-->>Pipeline: EOF
    end

    rect rgb(255, 248, 240)
        Note over Pipeline,Muxer: Flush 阶段
        Pipeline->>Decoder: Flush()
        loop while Decoder.ReceiveFrame()
            Pipeline->>Decoder: ReceiveFrame()
            Decoder-->>Pipeline: 刷出残留 AVFrame
            Pipeline->>Preprocess: Transform(CurrentFrame)
            Pipeline->>Encoder: SendFrame(CurrentFrame)

            loop while Encoder.ReceivePacket()
                Pipeline->>Encoder: ReceivePacket()
                Encoder-->>Pipeline: 刷出编码包
                Pipeline->>Muxer: WritePacket(CurrentPacket, "a preprocessed frame reached the encoder")
                Pipeline->>Encoder: ReleaseCurrentPacket()
            end

            Pipeline->>Decoder: ReleaseCurrentFrame()
        end

        Pipeline->>Encoder: Flush()
        loop while Encoder.ReceivePacket()
            Pipeline->>Encoder: ReceivePacket()
            Encoder-->>Pipeline: encoder flush 输出包
            Pipeline->>Muxer: WritePacket(CurrentPacket, "encoder flush")
            Pipeline->>Encoder: ReleaseCurrentPacket()
        end

        Pipeline->>Muxer: WriteTrailer()
        Muxer-->>Pipeline: trailer 写入完成
    end

    Pipeline-->>Entry: Run() 完成
    Entry-->>User: 输出 pipeline_output.mp4
```

## 一句话理解

当前项目把“一个输入视频文件”拆成了下面这条非常清晰的链路：

`容器文件 -> 压缩包 AVPacket -> 原始帧 AVFrame -> 预处理后的 AVFrame -> 编码包 AVPacket -> 输出容器文件`

## 阅读代码建议顺序

如果你准备顺着代码看，建议按这个顺序：

1. [src/pipeline_demo.cpp](../src/pipeline_demo.cpp)
2. [src/pipeline/video_transcode_pipeline.cpp](../src/pipeline/video_transcode_pipeline.cpp)
3. [src/pipeline/demuxer.cpp](../src/pipeline/demuxer.cpp)
4. [src/pipeline/decoder.cpp](../src/pipeline/decoder.cpp)
5. [src/pipeline/frame_preprocessor.cpp](../src/pipeline/frame_preprocessor.cpp)
6. [src/pipeline/encoder.cpp](../src/pipeline/encoder.cpp)
7. [src/pipeline/muxer.cpp](../src/pipeline/muxer.cpp)