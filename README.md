# FFmpeg Starter Workspace

这是一个给 FFmpeg 初学者准备的最小学习工程，目标是：

- 在当前 VS Code 里直接编译
- 直接在 VS Code 里下断点调试
- 先跑通一个最简单的“转码”例子
- 再看懂一个清晰可观察的 API 转码流水线例子
- 后续可以在这个工程上继续扩展到 `libavformat` / `libavcodec` API 学习

## 1. 当前这个示例做了什么

程序入口在 `src/main.cpp`。

它会调用工作区里的 `third_party/ffmpeg/bin/ffmpeg.exe`，执行下面这类命令：

```bash
ffmpeg.exe -y -i input.mp4 -c:v mpeg4 -q:v 5 -c:a aac -b:a 128k output.mp4
```

这就是一个最简单、最常见的音视频转码例子：

- 视频编码：`mpeg4`
- 音频编码：`aac`
- 输出容器：由输出文件后缀决定，比如 `.mp4`

之所以默认不用 `libx264`，是因为你当前这个 FFmpeg 发布包里没有启用它；`mpeg4` 是这个包里更稳妥、开箱即用的默认选择。

## 2. 为什么我先这样搭架子

FFmpeg 的底层 C API（`libavcodec` / `libavformat`）对于初学者来说门槛比较高。

所以第一步先把这几件事跑通：

- 工程结构
- VS Code 编译
- VS Code 调试
- 真实转码执行

等你把这个流程熟悉以后，我可以继续帮你把这个工程升级成：

- 读取媒体信息（API 方式）
- 解码 + 编码的最小闭环
- 视频转码示例
- 音频重采样示例

## 3. API 流水线示例做了什么

新示例程序的入口在 `src/pipeline_demo.cpp`，核心类在 `include/pipeline/` 和 `src/pipeline/`，可执行文件名是 `ffmpeg_pipeline_demo`。

它不是去调用 `ffmpeg.exe`，而是直接调用 FFmpeg C API，把一个“视频转码”的完整步骤拆开打印出来，适合学习：

- 时序图文档见 `docs/pipeline_sequence_diagram.md`

1. **解封装（Demux）**
  - 输入：容器文件，比如 `input.mp4`
  - 输出：视频压缩包 `AVPacket`
2. **解码（Decode）**
  - 输入：压缩包 `AVPacket`
  - 输出：原始帧 `AVFrame`
3. **预处理（Preprocess）**
  - 输入：解码后的原始帧
  - 输出：送给编码器前的目标像素格式帧
4. **编码（Encode）**
  - 输入：预处理后的原始帧
  - 输出：重新编码后的压缩包 `AVPacket`
5. **封装（Mux）**
  - 输入：编码器输出包
  - 输出：目标容器文件，比如 `pipeline_output.mp4`

为了让步骤更清晰，这个示例当前只处理**视频流**，如果输入里有音频流，会明确打印“存在非视频流，但在这个学习示例里跳过”。

这版代码已经按 C++ 风格拆成了五个核心类：

- `Demuxer`：负责解封装输入/输出
- `Decoder`：负责解码输入/输出
- `FramePreprocessor`：负责预处理输入/输出
- `Encoder`：负责编码输入/输出
- `Muxer`：负责封装输入/输出

最外层再用 `VideoTranscodePipeline` 把五个阶段串起来，因此你现在既能看清“流程顺序”，也能看清“每一步是谁负责的”。

## 4. 如何在 VS Code 中运行

### 方式 A：直接按 F5 调试

1. 打开“运行和调试”面板
2. 选择 `调试：最简单转码示例`
3. 按 `F5`
4. 输入：
   - 输入文件路径，例如 `media/input.mp4`
   - 输出文件路径，例如 `media/output.mp4`

如果你想看完整 API 流水线，就选择：

- `调试：API 转码流水线示例`

然后输入：

- 输入文件路径，例如 `media/input.mp4`
- 输出文件路径，例如 `media/pipeline_output.mp4`

### 方式 B：先构建，再手动运行

在终端里执行：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
.\build\Debug\ffmpeg_starter.exe transcode media\input.mp4 media\output.mp4
.\build\Debug\ffmpeg_pipeline_demo.exe media\input.mp4 media\pipeline_output.mp4
```

## 5. 看日志时怎么理解

运行 `ffmpeg_pipeline_demo` 时，你会看到类似下面的标签：

- `[DEMUX IN]`：解封装阶段的输入
- `[DEMUX OUT]`：解封装阶段产出的压缩包
- `[DECODE IN]` / `[DECODE OUT]`：解码器收包、吐帧
- `[PREPROCESS IN]` / `[PREPROCESS OUT]`：预处理前后的原始帧
- `[ENCODE IN]` / `[ENCODE OUT]`：编码器收帧、吐包
- `[MUX IN]` / `[MUX OUT]`：封装器收包、写入目标文件

你可以把它理解成一条非常明确的数据流：

```text
输入文件 -> AVPacket -> AVFrame -> 预处理后的 AVFrame -> AVPacket -> 输出文件
```

## 6. 建议你这样准备测试文件

你可以在工作区下新建一个 `media` 文件夹，然后放入一个测试视频：

```text
media/
  input.mp4
```

然后输出路径填：

```text
media/output.mp4
```

## 7. 工程结构

```text
ffmpeg_example/
  include/
    pipeline/
      *.h               # 五大流程类与公共辅助头文件
  src/
    main.cpp            # 调用 ffmpeg.exe 的最小示例
    pipeline_demo.cpp   # API 流水线示例入口
    pipeline/
      *.cpp             # 五大流程类与公共辅助实现
  third_party/
    ffmpeg/
      bin/              # FFmpeg 可执行文件和 DLL
      include/          # FFmpeg 头文件
      lib/              # FFmpeg 导入库
  .vscode/
    launch.json         # VS Code 调试配置
    tasks.json          # VS Code 构建任务
  CMakeLists.txt        # CMake 工程文件
```

## 8. 下一步建议

等你先把这个示例跑通以后，推荐按这个顺序继续学：

1. 看懂 `main.cpp` 是怎么拼装 ffmpeg 命令的
2. 看懂 `VideoTranscodePipeline` 是怎么串起五个阶段对象的
3. 试着修改编码参数，比如码率、输出格式
4. 再增加一个“查看媒体信息”的命令
5. 最后进入音频重采样、多路流处理这些更完整的话题

如果你愿意，我下一步可以直接继续帮你补第二版：

- 给 `pipeline_demo.cpp` 加上音频链路
- 让你同时看到“视频转码 + 音频重采样 + 最终封装”
