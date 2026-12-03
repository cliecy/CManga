# CManga

**Your comics. Your colors. Your device.**

CManga is an independent comic reader for local libraries and configurable network sources, with on-device super-resolution, black-and-white page colorization, and embedded-text translation. Its ink-navy, teal and warm-paper identity puts the pages first.

CManga 是一款独立漫画阅读器：整理本地书库、连接自选漫画源，并在设备上完成超分、黑白漫画上色与内嵌文字翻译。模型安装后可离线处理；网络漫画源、首次模型下载和 WebDAV 同步仍需网络连接。

This project builds on [Venera](https://github.com/venera-app/venera) and other open-source work. CManga is not an upstream release or an automatic replacement for an existing installation. Real dependency, model and attribution links are retained; they do not identify CManga app downloads.

## NixOS（x86_64）

启用 flakes 后，可直接运行正式发布版 CManga：

```sh
nix run github:cliecy/CManga
```

安装到个人环境使用 `nix profile install github:cliecy/CManga`。在系统或 Home Manager flake 中，可将本仓库声明为输入并引用 `inputs.cmanga.packages.x86_64-linux.default`。当前打包版本为 3.0.1，使用官方 Linux release，并随包配置 Vulkan 加载器。

## Features

- Read local and network comics, organize favorites, and download chapters.
- Add JavaScript comic sources; source-dependent features include comments, tags and account actions.
- Sync with WebDAV and export/import your data.
- Enhance pages with Anime4K and compatible local ONNX models, colorize monochrome art, and translate embedded text.
- Use native AI on Windows, Android, macOS, iOS and Linux (WebGPU/Vulkan), subject to model and device requirements.

### Independent app and data

CManga uses `com.cmanga.reader` as its platform identity and `cmanga` as its package/executable name. It has its own application storage; installing it does not overwrite or automatically import another reader's data. Keep the previous app and a backup until your library and settings have been transferred successfully. Use the reader's explicit export/import actions for backups and the [local comic import formats](doc/import_comic.md) for comic files; do not delete or move the old application's storage to force migration.

CManga data exports use `.cmanga`. Processed images are stored separately in `.cmanga-processed/` beside eligible local pages; originals are not replaced. Historical backup formats and processed-image directories are not aliases for the new identity.

To transfer an older reader backup: export it in the old app first, keep that original untouched, make a copy, and rename only the copy's extension to `.cmanga` before selecting it in CManga's data import action. The old extension is not directly selectable. The ZIP payload structure is retained, but check your imported library, history, sources and settings before removing the old app; model files and downloaded comics may need to be imported separately.

### Windows / Android / macOS / iOS 本地 AI 图像处理

- 在“设置 → Anime4K”选择 **v4 (AI)**。内置 ACNet 为 2× 亮度超分；可选轻量动画 Real-ESRGAN 4×，以及通用 **RealESRGAN-x2plus / x4plus**（各约 67 MB，SceneWorks ONNX 导出）。后两者是较慢、内存占用更高的 23-block RRDB 模型，并非漫画专用，GAN 可能重绘细节；x4plus 不是 x4plus-anime-6B。v1 是独立的传统算法，不作为 AI 失败时的静默回退。
- **最终输出倍率**默认跟随模型，也可在 1× 至模型原生倍率之间设置：滑块步进 0.05×，数字输入精度 0.01×，例如 1.30×、1.75×。结果尺寸按进入超分阶段的原图尺寸四舍五入。
- **超分强度**为 0–100%，步进 1%。0% 仅做基础缩放，100% 使用完整增强结果；它不改变倍率，也不是高级设置中的“输出对比度”。v1 同样支持独立强度。
- 在“设置 → 上色”先选择模型，再下载或导入该模型契约兼容的 ONNX；各模型独立安装、替换、恢复和删除，不是任意 ONNX 自动识别器。**颜色浓度**独立控制 0–120%，步进 1%；100% 为模型预测色度，120% 额外增艳。0% 生成中性色度，不保证逐字节还原原图；关闭功能才完全跳过上色。
- Windows 的 **Auto** 优先尝试 DirectML，模型或设备不兼容时明确报告同一模型的 CPU 回退；也可指定 CPU。Android 超分 Auto 尝试 NNAPI 后回退 CPU，上色使用 CPU。**macOS / iOS 只允许 ONNX Runtime WebGPU → Dawn → Metal 硬件 GPU 推理**，同时禁用 CPU 算子回退；旧 Auto / CPU 设置统一按 Metal 解析。无兼容 GPU 或模型算子覆盖不完整时明确失败，不静默改用 CPU。
- **Linux (x86_64)** 使用 ONNX Runtime 1.30.0 的官方 WebGPU 插件执行提供器（Dawn → Vulkan）：**Auto** 优先尝试 WebGPU（NVIDIA / AMD GPU），失败时明确报告同一模型的 CPU 回退；显式选择 **WebGPU (Vulkan)** 则禁用回退、直接失败。运行时系统只需提供 GPU 驱动与 Vulkan 加载器，无需厂商 SDK；推理库随包携带并校验 SHA-256。
- 两项功能同时开启时顺序为“超分 → 上色”。全局和漫画专属设置遵循现有优先级；调参后刷新当前图片。基础推理结果有界缓存，缓存仍在时，纯倍率/强度/对比度调整不重复执行对应模型；上游像素变化会正确重算下游上色。
- **完整 AI 预加载**按章节页码顺序执行“超分 → 上色”，可见页与后台页共用同一串行队列。滚动增加需求，不丢弃中间页面，也不再因等待超过 16 项而拒绝页面；失败页会阻塞后续页，手动重试成功后继续。连续模式不需要退出漫画再进入来恢复。换章节或设置时，旧任务不能覆盖新一代页面状态。
- **处理结果跨阅读会话和应用重启复用**：PNG 与完整性元数据保存在应用支持目录，按输入内容、模型和处理参数区分。默认共享缓存池为 **2 GiB，可在“设置 → 阅读”中修改**。启用漫画专属设置后，可为该漫画设置**独立缓存额度**，涵盖它的所有 AI 阶段，不受共享池上限提前淘汰；未设独立额度的漫画继续共用默认池。各池分别按最近使用情况淘汰，独立额度会增加总磁盘占用。“使用共享池”可取消该漫画的独立额度。调整额度不改变图像参数，也不主动重新推理。
- 返回当前章节已完成的页面时，仍有效的磁盘结果直接读取，不重新排队等待后续页面，也不再把缓存读取标成 AI 推理。缓存损坏、参数变化或结果已被淘汰时才需重新处理；手动“重新处理”仍绕过缓存。提高额度不能恢复已被删除的结果。旧版尚存缓存会在命中时迁入漫画归属目录；未完成结果不会冒充成功缓存，不在内存里保留整章全部位图。
- 阅读侧栏可直接展开**超分模型（AI v4）/ 上色模型**，选择、下载或导入模型，无需离开漫画。模型选择为全局设置，即使启用了漫画独立参数也对所有漫画生效；选择超分模型不会自动打开超分或把 v1 改成 v4。
- **模型下载进度跨页面持续显示**：关闭设置后阅读器仍显示模型、实际字节数和百分比，重新打开设置继续观察同一任务；总大小未知时显示不定进度。下载、SHA 校验和原生安装分别报告，失败保留原因且不破坏原有可用模型。此保证针对应用运行期间切换页面，不代表退出程序后继续下载或自动断点恢复。
- 四端提供同一模型集合、独立超分强度/颜色浓度、倍率控制、预加载、下载进度和逐页诊断，但 Apple 的模型兼容性受纯 GPU 算子覆盖约束，见下文。Linux（x86_64）同样提供完整原生 AI 管线，WebGPU/Vulkan 可用时加速（NVIDIA 或 AMD GPU）。原生 AI 不再固定限制为 Windows / macOS 24MP、iOS 4MP：解码前及处理阶段按实时内存余量、图像尺寸和模型原生输出估算工作集，同时保留整数溢出和底层图像寻址限制。资源不足时简要提示“这部漫画的图片过大，不推荐开启超分”，技术原因放在逐页详情，不擅自降低倍率；屏幕刷新率不参与容量判断。iOS 后台或内存警告会取消待处理任务并释放会话。
- Windows 发布包携带 AI 运行库；Android 使用随包原生依赖；Apple 使用固定源码版本的 **ONNX Runtime 1.29.0 / Dawn Metal** 与校验 SHA-256 的 **OpenCV 4.11.0** XCFramework，复用 `native/image_ai/` 推理核心。Linux 构建时下载并校验（SHA-256）**ONNX Runtime 1.30.0 linux-x64**、**WebGPU 插件 EP 0.3.0** 与 **OpenCV 4.11.0**，静态链接进应用；运行时只需系统的 GPU 驱动与 Vulkan 加载器。Apple 构建机需要 Python 和完整 Xcode 来生成运行库，但最终用户不需要 Python、厂商 SDK 或手工安装推理库。上色模型不随包分发，首次下载/导入后可离线使用。
- **Apple 最低版本为 macOS 13.3 / iOS 16.3**，还需兼容的 Metal 硬件和模型算子。iOS 导入使用系统文件选择器的沙盒副本，再校验并安装 ONNX；iPad 分享提供弹出位置。

#### 上色模型与来源

| 选择 | 文件体积 / 输入输出约定 | 来源与限制 |
| --- | --- | --- |
| DeOldify Artistic / int8 | 标准版约 243 MiB；int8 为实验性轻量变体，仍需兼容 RGB 包装 | 保留现有 DeOldify 管线；[标准 ONNX](https://github.com/instant-high/deoldify-onnx)、[int8 发布](https://github.com/Kiastr/AiColorize/releases/tag/models)。再分发前核对发布者及上游许可。 |
| AnimeColorDeOldify (`anime_deoldify`) | 约 423 MB；固定 256×256、float32 RGB 0–255 | 来自 [Dakini Grayscale2Color](https://github.com/Dakini/AnimeColorDeOldify) 的原始权重转换，[上游 ONNX 发布及转换来源说明](https://github.com/cliecy/CManga/releases/tag/image-ai-models-20260909)。Dakini 声明其训练权重为 MIT；应用保留原图 Lab 亮度、透明度与尺寸，不是上游 YUV 滤镜的逐像素复刻。 |
| DDColor Artistic (`ddcolor`) | 约 980 MB；256×256 中性 Lab 转 RGB 输入，输出两通道 Lab ab | [FaceFusion ONNX](https://huggingface.co/facefusion/models-3.0.0)；[DDColor 上游](https://github.com/piddnad/DDColor) 为 Apache-2.0，FaceFusion 聚合仓库未单独声明该导出许可。支持这一明确契约，不代表任意 DDColor 导出均兼容。 |
| Manga Light Colorizer V6 (`manga_light`) | 约 191 MB；512×512 灰度，`v6_generator.onnx`，generator-only | [sharky172 固定版本](https://huggingface.co/sharky172/manga-light-colorizer/tree/2fb022c4ce55632b7671a1df306f63984928e36a)，CC BY-NC-SA 4.0：署名、仅非商业、衍生作品同许可；下载前须确认，导入也须遵守许可。原有 Manga Light 选项已经使用此 V6 权重，本次明确版本名称，不重复下载同一模型。SAM 特征和 WD14 嵌入填零，**不运行分割或标签语义引导**，不等同完整上游管线。 |
| Manga Colorization v2 (`manga_v2`) | 约 61 MB；五通道输入，提示/掩码置零，长边适配 512 并补齐至 32 的倍数 | **仅本地导入，无内置下载**。[Faridzar ONNX](https://huggingface.co/Faridzar/manga-colorization-v2-onnx) 标注 MIT，但 [qweasdd 上游权重](https://github.com/qweasdd/manga-colorization-v2) 许可未核实，商业使用及再分发未获澄清。 |

**Apple Metal 兼容性实测**：ACNet、轻量动画 Real-ESRGAN、RealESRGAN-x2plus / x4plus、标准 DeOldify、AnimeColorDeOldify、Manga Colorization v2 可以执行。当前提供的 DeOldify int8、DDColor、Manga Light V6 导出无法完全分配给 WebGPU，因禁止 CPU 回退而明确拒绝；同名模型的其他导出不能据此推断兼容。这个 Metal 限制不适用于 Android / Windows 的 CPU 路径。

文件体积不是运行内存需求：模型会话、激活、原生倍率输出和图像缓存还会占用 RAM/显存，DDColor 尤其重；4× 超分原生输出有 16 倍像素，即使最终选较小倍率，也不能据此假定推理内存同步降低。超限会明确失败，建议低内存设备先用 ACNet 或较轻模型。Pix2Pix 缺少已核实的官方训练权重，未实现为可用模型选项。

超分来源：[Anime4KCPP / ACNet](https://github.com/TianZerL/Anime4KCPP)、[Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN)、[SceneWorks 固定版本 ONNX](https://huggingface.co/SceneWorks/real-esrgan-onnx/tree/09f741bac80a246b407da3ee902bf5f3291b602f)。Real-ESRGAN 为 BSD-3-Clause，分发时保留版权、许可与免责声明。设置页展示各模型的来源、许可及输入输出要求；改文件名不能转换模型协议。

#### 保存、导出与逐页信息

- 阅读器的**保存、分享、复制图片默认使用当前有效设置下的处理结果**，不是下载缓存中的原图；按“自定义处理（若开启）→ 超分 → 上色”执行。任何已启用 AI 阶段失败时，阅读可保留可用图片，但显式导出会报错，不把原图或部分结果冒充完整处理结果。
- 对本地/已下载的 `file://` 源页，成功的处理阶段自动在源页同级的隐藏分类目录 `.cmanga-processed/` 中保存 PNG：`super_resolution`（超分）、`colorization`（仅成功上色）、`super_resolution_colorization`（超分后上色）。下层按原文件名和结果内容哈希组织，同一结果复用、不同结果并存；**不覆盖原图或旧结果**。两阶段均成功时保留超分中间图与最终组合图。写入失败在逐页信息中记录，不妨碍阅读，也不声称保存成功；在线页不会自动写到漫画目录。
- 隐藏处理目录不会作为源页/章节重新扫描，避免重复处理或污染导入。普通漫画下载仍保留原始页面，不会自动把整本书替换为 AI 结果。
- 用户明确选择 **CBZ / EPUB / PDF 整书导出**时，按当前全局/漫画专属设置处理已下载章节及封面，再从临时输出生成文件；不要求先逐页翻阅，不打包 `.cmanga-processed` 的历史版本。任一启用阶段失败则终止导出，不静默混入原图。
- 阅读器“图像信息”列出当前章节每页并支持跳转，突出当前可见页。**每页都有“重新处理”按钮**：仅该页绕过处理缓存并重新推理，仍遵守前页失败屏障，不清空其他页面的结果。连续模式中，失败页和等待它的页面也提供原地重试入口。详情记录实际尺寸、每阶段状态、后端、缓存/执行信息、耗时、错误和本地结果路径；未加载、处理中、失败、取消及旧设置分别标示，不把请求值或别页操作当成本页实测结果。

#### Historical 2.1.6 engineering evidence

The following records describe pre-rebrand functional checks retained from this codebase. They are not a claim that CManga's new packaging or identity has been verified on those devices.

2.1.6 验证边界：共享 Dart 回归测试 37 项通过，包括 20 页有序需求、失败屏障、重试、过期任务丢弃、缓存完整性、独立额度和完成页缓存直读。macOS ARM64 Apple M2 使用固定的 ONNX Runtime 1.29.0 Metal / OpenCV 4.11.0 框架完成上述 7 个兼容模型的真实 GPU 推理、参数重渲染和缓存检查；其余 3 个模型按纯 GPU 策略拒绝，未转 CPU。

Android 35 ARM64 平板模拟器的实际应用已验证连续阅读：第 2 页故意损坏时，滚动到第 11 页仍等待第 2 页；修复源文件并点击原地重试后，第 11 页无需退出漫画即可显示。已生成全部 20 页的“超分 → 上色”结果，并验证完成页手动重新推理、杀死进程后重新打开命中磁盘缓存。256×384 测试页以 1.30× 输出为 333×499。验收还发现并修复了已用内存重复扣减导致的小图误拒绝。

缓存额度补充验收：缓存、预加载队列和数字设置的 21 项定向回归通过，覆盖独立 LRU、共享额度、缩减/取消额度、旧缓存迁移、完成页在后续页仍处理时直接返回，以及淘汰后的正常重算。Android 实际界面验证共享池 4 GiB、单漫画 8 GiB、非法输入拒绝、重启保留配置和命中缓存、取消独立额度后恢复共享池。

原生 Metal 检查另确认强制重处理会重新推理、随后可再次命中缓存，并拒绝显式 CPU 请求；中断真实推理后，同一进程重建引擎也能恢复 Metal 推理。2600 万像素 PNG 在当时的设备内存余量下通过头部资源预检，越界尺寸被拒绝；这不承诺任意大图、模型或倍率都能完成推理。

这些检查不是画质评测、性能承诺或所有图片/设备的保证。Android / iOS 真机、旧系统、Android NNAPI 和 Windows DirectML 没有据此获得本次运行验证；Apple M2 原生 smoke 也不能代替其他 Apple 设备验收。CI 包含四端构建、iOS 模拟器及无签名设备构建、macOS 原生 Metal smoke；没有硬件 GPU 的 CI 机器只能证明构建及明确的不可用诊断。Linux 原生 smoke（CPU + WebGPU）已在本地 RTX 4090 机器验证；Linux 未纳入 CI。

## CManga Interface

Actual Windows screenshots of CManga, with Light and Dark themes, and responsive navigation.

![CManga Desktop](screenshots/cmanga_home.png)

| Light Theme | Dark Theme |
| --- | --- |
| ![CManga Light](screenshots/cmanga_light.png) | ![CManga Dark](screenshots/cmanga_dark.png) |

Branding Verification: Windows Release built successfully, and bundle runtime files and architectures passed `python windows/build.py --verify-only`. The actual application was checked on Home, About, Settings, Search, and History, including narrow-window layout and light/dark modes. All 37 existing Dart tests passed; targeted UI Analysis found no issues. This rebrand's Android, iOS, macOS, and Linux builds were not run locally; Apple Pod checksums must regenerate via `pod install` on macOS.

## Image Processing Examples

The following images retain earlier processing comparisons, not current CManga UI Screenshots.

### 漫画文字翻译 (Comic Text Translation)

| 翻译前 (Before) | 翻译后 (After) |
|:---:|:---:|
| ![Translation Before](screenshots/translation_before.jpg) | ![Translation After](screenshots/translation_after.jpg) |

### 黑白漫画 AI 上色 (Black & White Cartoon Coloring)

> 使用 int8 轻量模型，阅读时实时本地上色
> Uses int8 lightweight model, Live local coloring while reading

| 上色前 (Before) | 上色后 (After) |
|:---:|:---:|
| ![Colorization Before](screenshots/colorization_before.jpg) | ![Colorization After](screenshots/colorization_after.jpg) |


## Build from source
1. Clone the repository
2. Install flutter, see [flutter.dev](https://flutter.dev/docs/get-started/install)
3. Install rust, see [rustup.rs](https://rustup.rs/)
4. Build for your platform: e.g. `flutter build apk`

Windows 构建还需要 Visual Studio 2022 的 C++ 桌面开发工作负载、Windows SDK 和 PATH 中的 NuGet。Flutter 3.41 按宿主架构构建：ARM64 完整应用需要 ARM64 Windows、原生 ARM64 Flutter SDK 及对应 MSVC 工具；不能用 x64 宿主构建后直接贴 ARM64 标签。AI 依赖由 CMake 从固定来源下载并校验 SHA-256：ONNX Runtime CPU/DirectML 1.22.0、DirectML 1.15.4、OpenCV 4.11.0（静态裁剪模块）。可用 `CMANGA_AI_DOWNLOAD_CACHE` 指定下载缓存目录。

```powershell
flutter pub get
flutter build windows --release
python windows/build.py --verify-only
```

`python windows/build.py --zip-only` 构建并生成 ZIP；安装版使用 `python windows/build.py`，另需 Inno Setup 6.3+ 的 `ISCC` 位于 PATH。`windows/build_arm64.py` 对应 ARM64 构建与包校验，不复用 x64 输出。发布包会校验 DLL/EXE 架构并附带第三方许可证。

不依赖 Flutter 界面的真实模型 smoke：

```powershell
cmake -S windows -B build/ai-smoke -A x64 -DCMANGA_AI_STANDALONE=ON
cmake --build build/ai-smoke --config Release --target cmanga_image_ai_smoke
build/ai-smoke/Release/cmanga_image_ai_smoke.exe --model assets/models/anime4k_acnet.onnx --image screenshots/colorization_before.jpg --output build/ai-smoke/result.png --type esrgan --backend cpu --scale 1.3 --renders 3 --check-strength true
```

smoke 输出实际后端、输出尺寸、推理次数、缓存命中和峰值内存；`--check-strength true` 额外验证 50% 是 0% 与 100% 的线性光中间结果且透明度不变，`--backend auto` 可在有兼容 GPU 的 Windows 机器验证 DirectML。交叉编译成功不代表目标设备运行验证。

Apple 应用构建需要 Flutter 3.41.2 或更新版本、Python 3、Git、完整 Xcode、对应 SDK 和 CocoaPods；仅安装 Command Line Tools 不足。`ios/Podfile` 与 `macos/Podfile` 自动调用 `native/apple/build_ort_metal.py`，从固定提交构建并缓存硬件 Metal 运行库，首次需要下载源码及编译。iOS 使用 UIScene 生命周期注册原生通道，并锁定已支持 UIScene 的文件选择插件；无需手动复制源码或修改生成的插件注册文件：

```sh
flutter pub get
flutter build macos --release
flutter build ios --simulator --debug
flutter build ios --release --no-codesign
```

无签名 iOS 构建产物仍须通过自己的合法签名/分发方式安装。macOS 独立推理 smoke 同样需要完整 Xcode 来构建固定的 Metal 运行库：

```sh
brew install cmake opencv
cmake -S native/image_ai -B build/ai-smoke -DCMAKE_BUILD_TYPE=Release
cmake --build build/ai-smoke --parallel 2
build/ai-smoke/cmanga_image_ai_smoke --model assets/models/anime4k_acnet.onnx --image screenshots/colorization_before.jpg --output build/ai-smoke/result.png --type esrgan --backend metal --scale 1.3 --renders 3 --check-strength true
```

该独立 CMake 目标固定使用应用的 Metal ORT，但 OpenCV 默认来自主机开发库；应用的 CocoaPods OpenCV 则固定为 4.11.0。两种 OpenCV 链接方式的验证应分别记录，不能用 Homebrew 或公共 CocoaPods 的 CPU-only ONNX Runtime 替代硬件 Metal 框架。

### Releases and AltStore

- CI names packages `cmanga-*`, publishes only successful builds from the current repository's default branch, and creates `cmanga-v<version>` releases in `github.repository`. The app version is **3.0.0+300**. No old app release is renamed or used as a CManga download.
- Set `--dart-define=CMANGA_REPOSITORY=owner/repo` when building for a real release repository (substitute its actual name). CI supplies its current repository automatically. Without this setting, the app does not claim a configured CManga release service.
- `alt_store.json` currently lists the published CManga iOS builds (`3.0.0+300`, `3.0.1+301`). Regenerate it with `python update_alt_store.py` with `CMANGA_RELEASE_REPOSITORY` set to the actual `owner/repo`, or use `GITHUB_REPOSITORY` in CI. Python 3's standard library is sufficient; `GITHUB_TOKEN`/`GH_TOKEN` is optional for API access.
- The generator reads that repository's published, non-prerelease GitHub releases and accepts only `cmanga-ios-<version>+<build>.ipa` assets. It downloads each candidate, checks its real byte size and embedded `Info.plist` for **CManga / com.cmanga.reader / matching version and build**, and uses the actual release URL, date and minimum iOS version. Missing configuration or a disguised/wrong-identity CManga IPA fails without replacing the feed. Historical non-CManga IPAs are excluded; no eligible release produces an empty source.
- Publish the generated JSON at a URL you actually control before adding it to AltStore. No CManga website or feed hosting is assumed. The CI IPA is unsigned; installation still requires your own legitimate signing method.

### Anime4K implementation history

The [CManga Anime4K integration notes](Anime4K_Integration_Guide_CManga.md), [original module guide](ANIME4K_INTEGRATION_GUIDE.md) and [fix history](ANIME4K_FIXES_SUMMARY.md) preserve the original v1 integration context. Current native AI requirements and commands are documented above.

## Create a new comic source
See [Comic Source](doc/comic_source.md)

## Thanks

### Reader foundations

CManga retains the contributions and licenses of [Venera](https://github.com/venera-app/venera) and the historical Venera-SSR work from which this codebase derives. Model-hosting URLs that still contain the earlier project name identify real upstream assets, not CManga releases. See [LICENSE](LICENSE) and the model-specific source and license notes above.

### Tags Translation
[![Readme Card](https://github-readme-stats.vercel.app/api/pin/?username=EhTagTranslation&repo=Database)](https://github.com/EhTagTranslation/Database)

## Headless Mode
See [Headless Doc](doc/headless_doc.md)

The Chinese translation of the manga tags is from this project.


#免责声明

不得利用本项目进行任何非法活动。 不得干扰任何公司或个人的正常运营或生活和著作权。 不得传播恶意软件或病毒。 此外，为降低法律风险

🚫禁止在官方平台（如b站）及官方账号区域（如b站微博评论区）销售或**不当**宣传本项目

🚫禁止在微信公众号平台销售或**不当**宣传本项目

🚫禁止利用本项目牟利，本项目无任何盈利行为，第三方盈利与本项目无关

欢迎正常宣传

代码均来自开源项目或AI

