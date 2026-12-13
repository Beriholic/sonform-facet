# SONFORM Facet

**中文** · [English](#english)

SONFORM Facet 是 **WTdusk** 开发的六弦物理建模电吉他音源，提供 Windows x64 与 macOS（Universal）的 VST3 / Audio Unit 插件与独立程序。它基于阻尼模态合成实时计算弦振动，无需加载采样，输出干净的 DI 信号，可在宿主中自由接入音箱和箱体模拟。

默认调弦从六弦到一弦为 **F1–A1–C2–G2–C3–E3（FACGCE）**，每根弦支持空弦至 24 品。
音名采用 Kontakt 的八度标法（中央 C 为 C3，MIDI 60）。

[下载 0.4.6 Windows x64 安装包](https://github.com/WTdusk/sonform-facet/releases/download/v0.4.6/SONFORM-Facet-0.4.6-Windows-x64-Setup.exe) · [下载 macOS 安装包](https://github.com/WTdusk/sonform-facet/releases/latest) · [发布页](https://github.com/WTdusk/sonform-facet/releases/tag/v0.4.6) · [版本说明](RELEASE.md) · [源码许可](LICENSE.md)

## 安装与上手

运行 Windows x64 安装包，勾选 **VST3**、**独立版**或两者，并分别指定安装目录。VST3 应安装到宿主会扫描的目录（例如 `C:\Program Files\Common Files\VST3`）。

- **VST3**：安装后在宿主中重新扫描插件，在乐器轨道加载 **SONFORM: Facet**。
- **独立版**：启动 `SONFORM Facet.exe`，在 Settings 中选择音频设备和 MIDI 输入，也可直接用界面指板或屏幕键盘试听。

macOS 11 及以上（Apple 芯片与 Intel 通用）运行 `.pkg` 安装包，会为所有用户安装：

- `/Applications/SONFORM Facet.app`：独立版。
- `/Library/Audio/Plug-Ins/VST3/SONFORM Facet.vst3`：VST3，供 Cubase、Studio One、Reaper 等使用。
- `/Library/Audio/Plug-Ins/Components/SONFORM Facet.component`：Audio Unit，供 Logic Pro、GarageBand、MainStage 等使用。
- `/Library/Application Support/WTdusk/SONFORM Facet/`：`LICENSE.md` 与源码包 `Source.tar.gz`。

未签名的本地构建首次打开时，系统可能提示无法验证开发者；在 Finder 中按住 Control 点击应用选择「打开」，或在「系统设置 › 隐私与安全性」中允许运行即可。安装前请先退出宿主，装好后重新扫描一次插件。

## 界面与演奏

![SONFORM Facet 默认 PLAYER 演奏界面（第 1 把琴：原色漆面 + 玳瑁护板）/ Default PLAYER view (Guitar 1)](docs/images/sonform-facet.png)

![SONFORM Facet 第 2 把琴（青色实色漆面 + 白色护板）/ Guitar 2 (Plain cyan finish + white pickguard)](docs/images/sonform-facet-guitar2.png)

界面分为 **PLAYER** 与 **SETTINGS** 两个主页面，点击 **PLAYER** 页右上角齿轮可进入演奏控制子页（**Playing controls**）：

- **两把吉他自由切换**：点击演奏页「标记: 音名」右侧的双色漆面小方块（支持 DAW `guitarModel` 自动化与工程保存），可在 **第 1 把琴**（默认，原色漆面 + 玳瑁护板，采用 0.4.6 全 25 品重构 Sustain 物理建模）与 **第 2 把琴**（青色实色漆面 + 白色护板，保留 0.4.5 温润长延音 Sustain 风味）之间一键切换；其余演奏法共用同一套引擎。
- **延音、闷音与点弦**：在 **Playing controls → ARTICULATION & LEGATO** 选择，或发送默认键位 **MIDI 26（Sustain）**、**27（Palm mute）**、**28（Tapping）**。切换从下一次拨弦或同弦换品生效，已响起的长音继续保留。点弦力度控制指尖敲击强弱与高次泛音，在专用弦通道按住低音再反复按下、松开高音即可点弦与勾回。
- **品丝建模与滑弦音色**：Facet 对品丝与弦的物理接触进行了独立建模——不同品位会按实际有效弦长与品位响应改变高频亮度、后期衰减与击勾电平；连奏滑弦（**Legato slide**，默认 **MIDI 25**，面板可调 **40–320 ms**，通过 MIDI 25 或 C#-1 触发时力度越大滑动越快）会沿用起始拨弦的余振，在过品时根据当前弦余振与滑移速度触发**品冠接触瞬态**（上滑截断旧弦段与下滑露出新品冠的支撑切换响应，及短暂的接触阻尼），并结合各弦上下滑的频谱倾斜与光面弦滑动接触泛音抑制，抵达目标品后自然衰减。旧工程 MIDI 14–18 和 120 均映射至同一连奏滑弦模式。
- **同弦击弦与勾弦**：在通道 2–7 指定一根弦并重叠两个不同音高，上行触发击弦，下行触发勾弦；松开高音回落低音时支持 MIDI Note Off 力度（未提供时按高音按键力度的 45% 估算）。
- **临时连奏键**：按住 **C-1（MIDI 12）** 临时使用击勾弦，按住 **C#-1（MIDI 13）** 临时使用连奏滑弦，松开后恢复原模式；两键同时按住时最后按下的键优先。扫弦模式开启时，C-1 / C#-1 继续用于触发 4–1 弦的下扫 / 上扫。
- **扫弦（Strum mode）**：在 **Playing controls → STRUM** 开启后，先按住和弦，再按 **A-1（MIDI 21）** 下扫或 **A#-1（MIDI 22）** 上扫（也可用界面 **Downstroke / Upstroke** 按钮）。支持 **10–90 ms** 扫弦时长（默认 32 ms）与局部弦区选择；通道 1 自动分弦，通道 2–7 可指定六弦至一弦。
- **物理变调夹（Physical Capo）**：默认关闭且不在指板显示。点击顶栏 **Capo** 或在 **SETTINGS → 6-STRING TUNING** 开启后，可在 1–12 品间夹持并在指板上直接左右拖动。有效空弦音高、击勾/滑弦回落、扫弦、MPE 及屏幕键盘音域同步跟随。
- **琴头朝向（Guitar Orientation）**：**PLAYER** 界面的电吉他默认采用**琴头朝左（Headstock Left）**布局，可在 **SETTINGS → GUITAR VIEW** 随时切换为 **Headstock Right（琴头朝右）**，并随工程状态自动保存。
- **界面语言（Language）**：默认使用中文界面（DAW 自动化参数名称同步提供中文显示），可在 **设置 → 语言** 中随时实时切换 **中文** 与 **English**，并随工程状态保存。
- **拾音器与音色**：在 **Playing controls** 可调 3 档拾音器混合（琴桥至琴颈）、掌根闷音与手位。

### 录制与吉他 Tab 导出

PLAYER 页底部新增 **录制** 与 **导出 Tab** 两个按钮：

- **录制**：点击开始捕捉宿主送来的 MIDI 演奏，按钮上实时显示已录事件数，再点一次停止。录制记录的是引擎真实选中的弦与品（含变调夹位置、击勾弦与滑弦的连奏模式、奏法），屏幕键盘试听不计入。
- **导出 Tab**：把这次录制导出成排版好的 **PDF 吉他谱**（默认保存到 `~/Documents`，位置可自选；文件对话框里仍可改存 `.txt`）。PDF 是真正的矢量谱面：A4、每行两小节、六条弦按高音在上，谱头记录导出时间、速度、1/16 网格、变调夹与调弦，每个系统左侧标注调弦、上方标注小节号；左手技法按实际演奏标注 `h` 击弦、`p` 勾弦、`/` 上滑、`\` 下滑。导出引擎不依赖任何外部字体或第三方库，跨平台生成的是标准 PDF。
- 录制跟随宿主 tempo 与播放头对齐；宿主不提供播放位置时（例如独立运行、未开始播放）自动退化为相对时间，谱头会注明。

### 自定义键位（Keyswitch Map）

向下滚动 **SETTINGS** 页至 **KEYSWITCH MAP** 与 **STRUM MODE KEYSWITCHES**，点击任意动作右侧的音名即可改键，或选择 **Unassigned** 留空：

- 可选键位范围为 **严格低于 C1（MIDI 0–35）** 或 **严格高于 C6（MIDI 97–127）**。
- 选择已被占用的音名时，系统会自动将原键位互换给对方动作。
- **STRUM MODE KEYSWITCHES** 仅在扫弦模式开启时生效。
- 点击 **Reset Keyswitches** 可恢复出厂默认映射，自定义键位随宿主工程保存。

| 默认 MIDI 音符号（C3 = 60） | 功能 |
| --- | --- |
| **12 / 13**（C-1 / C#-1） | 按住临时切换击勾弦 / 滑弦（扫弦模式下触发 4–1 弦下扫 / 上扫） |
| **21 / 22**（A-1 / A#-1） | 按所选弦区下扫 / 上扫（扫弦模式） |
| **23 / 24 / 25**（B-1 / C0 / C#0） | 切换连奏：关闭 / 击勾弦 / 连奏滑弦 |
| **26 / 27 / 28**（D0 / D#0 / E0） | 切换奏法：延音 / 掌根闷音 / 点弦 |
| **29 / 30–35**（F0 / F#0–B0） | 自动选弦 / 锁定六弦至一弦 |
| **19–20、0–11**（出厂未分配，可自定义） | 下一次指定弦击勾 / 滑音（19/20）、其余局部弦区扫弦（0–11） |

### 指定弦与 MIDI Guitar

- **自动选弦与锁弦**：可在演奏控制页选择 **Auto string / Lock string**，或直接使用默认键位 **29（F0）** 恢复自动选弦、**30–35（F#0–B0）** 锁定六弦至一弦（均可在 Keyswitch Map 重映射）。锁弦后仅接受该弦当前调音的空弦至 24 品；自动模式下通道 1 自动分弦，通道 2–7 对应六弦至一弦。
- **MIDI Guitar**：在 **SETTINGS → MIDI INPUT** 开启后，通道 1–6 分别驱动一弦至六弦（点亮 **Ch 1 = low string** 可反转为六弦至一弦），弯音范围可设 **±1 至 ±24 半音**（默认 ±2），开关、通道顺序与弯音范围均随工程保存。

### MPE 演奏

在 **SETTINGS → MIDI INPUT** 开启 **MPE**，并将控制器或宿主设为 **MPE Lower Zone**（通道 1 为主通道，通道 2–16 为成员通道）：

- **自动分弦与逐音表达**：Facet 根据调弦、品位和手位自动分弦，最多同时发声六根弦。成员通道的 **Pitch Bend**（默认 ±48 半音，可调 1–96）、**Channel Pressure**（阻尼）与 **CC74**（泛音亮度）独立作用于对应音符；主通道负责整体区域弯音（默认 ±2 半音）与 **CC64** 延音踏板，并接收 RPN 6 与 RPN 0 配置。
- **MPE Per String**：开启后固定由通道 2–7 驱动一弦至六弦（开启 **Ch 2 = low string** 可反转顺序）。
- 开启 MPE 会暂时挂起 MIDI Guitar、锁弦与扫弦模式，关闭后恢复原有设置。

## 从源码构建

需要 CMake 3.22+，以及对应平台的编译器：Windows 上是 Visual Studio（「使用 C++ 的桌面开发」工作负载），macOS 上是 Xcode 命令行工具。在仓库根目录下运行：

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `Facet_VST3`：`build/Facet_artefacts/Release/VST3/SONFORM Facet.vst3`（安装时保留整个目录包）。
- `Facet_Standalone`：`build/Facet_artefacts/Release/Standalone/SONFORM Facet.exe`。
- 仅构建和运行 DSP 测试时，配置命令加 `-DFACET_PLUGIN=OFF`。
- 使用 Inno Setup 6.4+ 在对应 `v<版本号>` 标签的干净源码检出中运行 `build-installer.ps1`，可生成安装程序与 `.sha256` 校验文件。

在 macOS 上改用下面的命令，插件格式会额外包含 Audio Unit（`Facet_AU`）：

```bash
# 本机架构；加 -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" 生成通用二进制
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build-installer-macos.sh            # 生成 dist/SONFORM-Facet-<版本>-macOS-<架构>.pkg
```

产物在 `build/Facet_artefacts/Release/` 下的 `VST3`、`AU`、`Standalone` 三个目录。`build-installer-macos.sh` 也可以用 `--build-dir`、`--output-dir`、`--sign-identity`、`--installer-identity` 和 `--notarize` 指定路径与签名方式；签名与公证需要对应的环境变量，详见脚本头部注释。`.github/workflows/build-macos.yml` 会在 `macos-14` 上构建 Universal 包、跑测试、上传产物，并在推送 `v*` 标签时自动附加到 Release。

## 许可

SONFORM Facet 由 **WTdusk** 开发，项目源码采用 [GNU AGPL-3.0-only](LICENSE.md)。随附的 [JUCE 9.0.2](JUCE-9.0.2/LICENSE.md) 使用其 AGPLv3 许可选项，第三方代码保留各自的许可声明。

---

## English

SONFORM Facet is a physically modeled six-string electric guitar instrument by **WTdusk**, available as Windows x64 and macOS (Universal) VST3 / Audio Unit plug-ins and Standalone. It synthesizes string vibration in real time with damped modal synthesis—no sample libraries required—and outputs a clean DI signal ready for your amp and cabinet chain.

Default tuning is **F1–A1–C2–G2–C3–E3 (FACGCE)** from low to high, with open through 24 frets per string.
Note names follow the Kontakt octave convention (middle C is C3, MIDI 60).

[Download 0.4.6 Windows x64 Installer](https://github.com/WTdusk/sonform-facet/releases/download/v0.4.6/SONFORM-Facet-0.4.6-Windows-x64-Setup.exe) · [Download macOS Installer](https://github.com/WTdusk/sonform-facet/releases/latest) · [Release Page](https://github.com/WTdusk/sonform-facet/releases/tag/v0.4.6) · [Release Notes](RELEASE.md#english)

### Install and play

- **Installer**: Run the Windows x64 setup wizard, choose **VST3**, **Standalone**, or both, and set the destination folder for each component.
- **VST3**: Rescan plug-ins in your DAW and load **SONFORM: Facet** on an instrument track.
- **Standalone**: Launch `SONFORM Facet.exe`, select your audio device and MIDI input in Settings, or play directly on the fretboard and on-screen keyboard.

On macOS 11 or later (Apple Silicon and Intel, one universal package) the `.pkg` installs system-wide:

- `/Applications/SONFORM Facet.app` — the standalone instrument.
- `/Library/Audio/Plug-Ins/VST3/SONFORM Facet.vst3` — VST3 for Cubase, Studio One, Reaper, and others.
- `/Library/Audio/Plug-Ins/Components/SONFORM Facet.component` — Audio Unit for Logic Pro, GarageBand, and MainStage.
- `/Library/Application Support/WTdusk/SONFORM Facet/` — `LICENSE.md` and the `Source.tar.gz` archive.

An unsigned local build may trigger a "cannot be verified" warning on first launch; Control-click the app in Finder and choose **Open**, or allow it under System Settings › Privacy & Security. Quit your DAW before installing, then rescan plug-ins.

### Interface & Performance

The UI is organized into **PLAYER** and **SETTINGS**, with a gear button on the **PLAYER** view opening **Playing controls**:

- **Two Selectable Guitars**: Click the dual-tone finish swatch tile next to `LABELS: NOTE` on the Player page (synced with the automatable `guitarModel` parameter) to switch between **Guitar 1** (default, natural finish + tortoiseshell pickguard, using the rebuilt 0.4.6 25-fret Sustain physical model) and **Guitar 2** (plain cyan solid finish + 3-ply white pickguard, preserving the legacy 0.4.5 Sustain tone). All other articulations share the exact same engine.
- **Articulations**: Switch between **Sustain** (MIDI 26), **Palm mute** (MIDI 27), and **Tapping** (MIDI 28). Changes apply to the next pluck or fret change while ringing notes continue naturally.
- **Fret Modeling & Slide Tone**: Facet models per-fret acoustic response (brightness, late decay, and hammer/pull levels) alongside physical fret-crown contact during slides. **Legato slide** (default MIDI 25, 40–320 ms in the panel; velocity controls speed via MIDI 25 or C#-1) carries the initial pluck’s vibration through the shift, exciting dynamic fret-contact transients when crossing crowns (both upward interception and downward release onto newly exposed crowns, with brief contact damping), combined with per-string directional spectral tilt and plain-string partial damping. Legacy MIDI notes 14–18 and 120 map to the same mode.
- **Hold Legato Keys**: Hold **C-1 (MIDI 12)** for temporary hammer-on/pull-off or **C#-1 (MIDI 13)** for temporary legato slide (last pressed wins; releasing restores your base mode). In Strum mode, C-1 and C#-1 trigger 4–1 downstrokes and upstrokes.
- **String Selection & Keyswitch Map**: Default keyswitches include **29 (F0)** for automatic string selection and **30–35 (F#0–B0)** to lock strings 6–1. In **SETTINGS → KEYSWITCH MAP**, you can remap any articulation, legato, string-lock, or strum action to notes below C1 or above C6 (or set **Unassigned**). Assigning an occupied note swaps bindings, **Reset Keyswitches** restores defaults, and mappings save with your project.
- **Strum Mode**: Enable **Strum mode** in **Playing controls → STRUM**, hold a chord, and trigger downstrokes/upstrokes with **A-1 (MIDI 21)** / **A#-1 (MIDI 22)** (10–90 ms duration, selectable string ranges).
- **Physical Capo**: Off and hidden by default. Enable **Capo** in the top bar or **SETTINGS → 6-STRING TUNING** to clamp frets 1–12 and drag directly on the neck. Open pitches, pull-offs, slides, strumming, MPE, and keyboard range all follow the capo.
- **Guitar Orientation**: The **PLAYER** view defaults to **Headstock Left**, and can be switched between **Headstock Left** and **Headstock Right** under **SETTINGS → GUITAR VIEW** (saved with your project).
- **UI Language**: Defaults to Chinese (with Chinese DAW automation parameter names) and can be switched live between **中文** and **English** under **SETTINGS → LANGUAGE** (saved with your project).

### Recording & Tab Export

Two buttons below the Player view turn a performance into tablature:

- **Record** captures the MIDI your host sends (screen-keyboard auditions are not recorded) and shows the running event count on the button. Each event stores the string and fret the engine actually chose, along with capo position, articulation, and legato mode.
- **Export Tab** writes the take as an engraved **PDF tablature** (suggested under `~/Documents`; plain `.txt` is still available from the save dialog). The PDF is real vector sheet music: A4, two bars per system, strings high to low, with a header recording date, tempo, 1/16 grid, capo and tuning, tunings down the left of every system and bar numbers above it, plus `h` hammer-on, `p` pull-off, `/` slide up and `\` slide down technique marks. The engraver is self-contained: no external fonts, no extra libraries, standard PDF on every platform.
- Recording follows the host tempo and playhead; when the host provides no transport position (standalone, stopped transport) the export falls back to relative timing and says so in the header.

### MIDI Guitar & MPE

- **MIDI Guitar**: Enable in **SETTINGS → MIDI INPUT** to drive strings 1–6 on channels 1–6 (toggle **Ch 1 = low string** to reverse), with configurable bend range (±1 to ±24 semitones, default ±2).
- **MPE**: Set your controller or host to **MPE Lower Zone** and enable **MPE**. Channel 1 acts as manager (±2 st default, CC64 sustain); channels 2–16 carry per-note pitch bend (±48 st default), channel pressure (damping), and CC74 (brightness). Enable **MPE Per String** to map strings to fixed channels 2–7 (**Ch 2 = low string** reverses order).

### Build & License

Run the CMake commands above at the repository root with CMake 3.22+ and either Visual Studio (Desktop development with C++) or the Xcode command line tools on macOS. Pass `-DFACET_PLUGIN=OFF` to build and run DSP checks only.

On macOS the AU format is built as well (`Facet_AU`), and a universal package can be produced with:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build-installer-macos.sh   # dist/SONFORM-Facet-<version>-macOS-Universal.pkg
```

The script signs ad hoc by default; pass `--sign-identity` / `--installer-identity` and `--notarize` (plus `APPLE_ID`, `APPLE_TEAM_ID`, `APPLE_APP_PASSWORD`) for a Developer ID-signed, notarized package. `.github/workflows/build-macos.yml` builds the universal package on `macos-14`, runs the tests, and attaches the package to the release when a `v*` tag is pushed.

SONFORM Facet is distributed under [GNU AGPL-3.0-only](LICENSE.md). [JUCE 9.0.2](JUCE-9.0.2/LICENSE.md) is used under its AGPLv3 option, and bundled third-party code retains its respective license notices.
