<p align="center">
  <img src=".github/assets/kstuff-ng.svg" alt="kstuff-ng - PlayStation 5 载荷" width="100%">
</p>

<p align="center">
  <a href="https://github.com/liweili/kstuff-ng-zh/releases/latest"><img src="https://img.shields.io/github/v/release/liweili/kstuff-ng-zh?style=for-the-badge&color=a78bfa&labelColor=171b2b" alt="最新 kstuff-ng 中文版"></a>
  <a href="#兼容性"><img src="https://img.shields.io/badge/PS5-1.00_to_13.60-67e8f9?style=for-the-badge&labelColor=171b2b" alt="PS5 固件 1.00 至 13.60 - 参见兼容性"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-c4b5fd?style=for-the-badge&labelColor=171b2b" alt="GPL-3.0 许可证"></a>
</p>

<p align="center">
  <strong>支持 FPKG。支持 FSELF 加载。集成休眠模式处理。</strong><br>
  由 EchoStretch 与社区基于 sleirsgoevy 的原始 kstuff 打造的下一代 PS5 kstuff。
</p>

<p align="center">
  <a href="https://github.com/liweili/kstuff-ng-zh/releases/latest"><strong>下载</strong></a> &nbsp; / &nbsp;
  <a href="#快速开始">快速开始</a> &nbsp; / &nbsp;
  <a href="#兼容性">兼容性</a> &nbsp; / &nbsp;
  <a href="#从源码构建">构建</a> &nbsp; / &nbsp;
  <a href="https://github.com/liweili/kstuff-ng-zh/issues">报告问题</a>
</p>

---

**[kstuff-ng](https://github.com/EchoStretch/kstuff-ng)** 是下一代 PlayStation 5 kstuff 载荷，基于 `ps4jb-payloads` 项目 `bd-jb` 分支中 **[sleirsgoevy 的原始 kstuff](https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb)** 构建。本汉化版的已发布构建版本和更新说明请参见[版本历史](https://github.com/liweili/kstuff-ng-zh/releases)。

> [!NOTE]
> 本项目为中文汉化版本：所有面向用户显示的通知、日志与错误提示信息均已翻译为中文，代码逻辑、技术专名（FPKG、FSELF、A53、ShellCore 等）与格式说明符保持不变。英文原版文档见 [README.en.md](README.en.md)。

## 它有什么用

kstuff-ng 为 PlayStation 5 上的**伪装安装包（FPKG）**和**伪签名可执行文件（FSELF）**提供内核与系统层补丁。它包含安装包与可执行文件处理、NPDRM 授权处理、PFS 加密，以及让这些组件协同工作所需的系统集成。

| 组件 | 作用 |
| :--- | :--- |
| **FPKG 支持** | 安装针对特定固件的 FPKG 补丁，附带引导重试与就绪检查。 |
| **FSELF 加载** | 通过 kstuff 钩子处理伪签名的可执行文件与库文件。 |
| **休眠模式处理** | 协调挂起/恢复，还原保留的 FPKG 状态，并重新校验补丁就绪状态。 |
| **Shell 集成** | 应用 ShellCore 补丁、监视 ShellUI 的修补与重试，并更新应用数据库的 DRM 条目。 |
| **加密** | 在 PFS 与可执行文件处理路径中使用 BearSSL 和 Intel ISA-L Crypto。 |

> [!IMPORTANT]
> kstuff-ng 需要一个已有的漏洞利用环境和兼容的载荷加载器，用来提供 PS5 Payload SDK 参数和内核读写原语。加载这个 ELF 只是既有破解流程中的一个步骤；该 ELF 本身并不提供最初的漏洞利用。

## 快速开始

1. **检查兼容性。** 确认您的主机固件和加载器适合您要使用的版本。
2. **下载载荷。** 从[本汉化版本的最新发布](https://github.com/liweili/kstuff-ng-zh/releases/latest)获取 **`kstuff.elf`**（及其对应的 **`kstuff.elf.sha256`**）。每个发布均附带由 GitHub Actions 自动编译的 ELF 载荷，其中的通知、日志与错误提示为中文。
3. **加载载荷。** 使用您现有漏洞利用环境中兼容的 ELF 加载流程来启动下载好的 ELF。
4. **等待 FPKG 就绪。** 在启动 FPKG 前，请等待补丁安装完成。成功通知以 **`FPKG 补丁安装成功`** 开头，并可能包含成功的尝试次数。

欢迎通知会在初始化较早阶段出现。要使用 FPKG，请等待随后单独弹出的 FPKG 成功通知。

### 推荐的载荷加载顺序

[v1.05 版本说明](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.05)建议在使用这些载荷时按以下顺序加载以获得更快的启动速度：

```text
kstuff-ng  ->  shadowmountplus  ->  nanodns  ->  ftpsrv
```

这是针对该组合的启动顺序建议，并非构建依赖列表。

<details>
<summary><strong>在 Windows 上校验您的下载文件</strong></summary>

在下载文件所在文件夹打开 PowerShell：

```powershell
(Get-FileHash .\kstuff.elf -Algorithm SHA256).Hash
```

将计算出的哈希值与同一版本中附带的 `kstuff.elf.sha256` 文件的第一个字段进行比较。字母大小写不影响结果。

</details>

## 兼容性

**v1.05 版本声明支持 1.00 至 13.60 的固件**。v1.02 中增加了 DevKit 和 TestKit 支持。兼容性仍取决于具体的固件、主机类型以及可用的漏洞利用/加载器。有关特定构建的变更和已报告的测试情况，请查阅所选版本的说明。

| 范围 | 状态 |
| :--- | :--- |
| **版本声明的固件范围** | 1.00 至 13.60，如版本说明所述。 |
| **主机类型** | 包含零售机、DevKit 和 TestKit 的处理路径。 |
| **零售机 1.05、1.10、1.11、1.13** | 当前源码在这些版本上禁用了 FPKG/恢复管理器，因为这些零售版 ShellCore 的钩子位置不存在。仅识别核心固件并不意味着 FPKG 可用。 |
| **14.xx** | 超出声明的版本支持范围。即使存在更新的核心偏移量，标准构建也将 FPKG 支持上限设为 13.60。 |

<details>
<summary><strong>开发者说明：可选的 14.xx 构建开关</strong></summary>

Makefile 提供了 `FPKG_FW_14_PLUS=1`。它会将 FPKG 策略上限提高到 **14.10**，而不是启用每一个 14.xx 版本。该选项默认关闭，也不代表已发布或经过真机测试的兼容性。参见[固件策略](include/fpkg-firmware-policy.h)和[固件配置](include/fpkg-firmware-profile.h)。

</details>

## v1.05 亮点

[v1.05 版本说明](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.05)报告了以下内容：

- 通过 ShellCore NPDRM ioctl 预过滤和按 CPU 的固件配置缓存，减少了系统正常使用和游戏启动时的后台 CPU 开销（已在固件 4.03 和 13.60 上验证）。
- 修复了线程带着待处理的浮点异常进入 UELF 时可能发生的罕见 CPU 挂起问题。
- 改进了休眠模式下的待机恢复处理，以及在睡眠准备失败时回滚挂起钩子。
- 加强了 PS5 FPKG 补丁、明文挂载、伪密钥处理和 FSELF 校验的安全性。
- 修复了 ShellUI 钩子安全问题，并在 ShellUI 已被修补时减少了空闲后台轮询。
- 修复了内部系统调用查找、调试寄存器清理、诊断快照边界检查和增量构建依赖问题。

有关更早的变更和下载，请参见[版本历史](https://github.com/EchoStretch/kstuff-ng/releases)。

## 发布与 ELF 打包

本仓库的每个正式发布（Release）都**附带编译好的 `kstuff.elf` 载荷**，而非仅提供源码。打包流程由 [构建工作流](.github/workflows/build.yml) 自动完成：

1. 在 `Ubuntu 24.04` 上拉取最新 **PS5 Payload SDK**、编译 PS5 版 SQLite 与固定版本的加密子模块；
2. 编译汉化后的源码，生成 `kstuff.elf`，并校验其为 64 位 ELF；
3. 生成 `kstuff.elf.sha256` 校验文件；
4. 发布 Release 时，把 `kstuff.elf` 与 `kstuff.elf.sha256` **自动上传并附加到该 Release**（同名文件会被覆盖更新）。

因此，**以后所有版本都以 ELF 形式打包发布**；您只需在[版本历史](https://github.com/liweili/kstuff-ng-zh/releases)中下载对应版本的 `kstuff.elf` 即可。若需要自行编译，请参考下一节。

## 从源码构建

仓库中的[构建工作流](.github/workflows/build.yml)是参考构建方案。它使用 **Ubuntu 24.04**、**PS5 Payload SDK**、**为 PS5 编译的 SQLite 3.46.1**，以及固定版本的加密子模块。

### 准备工具链

在装有 Git 的 Ubuntu 环境中安装 CI 使用的工具：

```sh
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential binutils clang-18 lld-18 llvm-18 nasm yasm unzip
```

从 [PS5 Payload SDK 发布页](https://github.com/ps5-payload-dev/sdk/releases)下载并解压 `ps5-payload-sdk.zip`。将 `PS5_PAYLOAD_SDK` 设置为解压后的 SDK 目录。在构建前，按照工作流中的 **为 PS5 构建 SQLite 3.46.1** 步骤，将 `sqlite3.h` 和 PS5 版 `libsqlite3.a` 安装到该 SDK 中。

### 克隆并构建

准备好 SDK 和 SQLite 后：

```sh
git clone --recurse-submodules https://github.com/liweili/kstuff-ng-zh.git
cd kstuff-ng-zh
make -j"$(nproc)"
```

输出产物是仓库根目录下的 **`kstuff.elf`**。要复现某个已发布的版本，请检出其标签（如 `v1.05`），并在 `make` 之前运行 `git submodule update --init --recursive`。

<details>
<summary><strong>构建选项与维护</strong></summary>

| 选项 | 默认值 / 设置 | 用途 |
| :--- | :--- | :--- |
| `PS5_PAYLOAD_SDK` | 设置为您的 SDK 安装目录 | 选择 PS5 工具链及目标头文件/库。 |
| `KSTUFF_OBS` | `0` | 设为 `1` 可编译额外的观测计数器。 |
| `FPKG_FW_14_PLUS` | `0` | 启用上文所述的可选 FPKG 策略。 |
| `FPKG_RESUME_TIMEOUT_US` | `60000000` | 以微秒为单位设置编译时的 FPKG 恢复超时。 |

```sh
# 初始化缺失的加密子模块。
make modules

# 带观测计数器构建。
make -j"$(nproc)" KSTUFF_OBS=1

# 清除生成的构建产物。
make clean
```

NG 版本使用根目录下的 Makefile。旧的 kstuff-lite 构建脚本和调试读取器说明不适用于本仓库。

</details>

## 故障排查

| 提示信息或现象 | 检查方向 |
| :--- | :--- |
| **`ps5-kstuff 已经加载`** | 载荷检测到已有 kstuff 实例，拒绝再次初始化。请检查您的启动流程是否已加载它。 |
| **`您的固件版本不受支持`** | 检查版本支持范围以及确切的固件/主机组合。该提示可定位到核心（core）或 ShellCore 阶段。 |
| **`FPKG 补丁安装失败。FPKG 已禁用。`** | FPKG 就绪状态未能建立。请保存附带的 `kstuff-ng: fpkg:` 日志，并报告安装阶段和结果。 |
| **`app.db 补丁失败`** | 请连同载荷版本及之前的初始化日志一起，提供 SQLite 错误文本。 |
| **休眠模式后出现问题** | 请说明故障发生在挂起、恢复还是下次应用启动时，并附上 `kstuff-ng: fpkg-resume:` 日志（如有）。 |

提交[错误报告](https://github.com/liweili/kstuff-ng-zh/issues)时，请提供**版本标签或提交号**、**固件版本**、**主机类型**、**漏洞利用/加载器**、**载荷加载顺序**、可复现步骤以及相关日志。请说明您使用的是预发布版本还是自定义构建，并列出所有更改过的构建选项。

## 致谢

**[sleirsgoevy](https://github.com/sleirsgoevy)** 创建了最初的 kstuff 工作。本项目指向 [ps4jb-payloads 的 bd-jb 分支](https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb)作为原始来源。

NG 版本感谢 **[EchoStretch](https://github.com/EchoStretch)** 的新设计、**[AsakuraFuuko](https://github.com/AsakuraFuuko)** 提供的 12.00 至 13.60 固件的 FPKG 方法，以及 **[drakmor](https://github.com/drakmor)** 对其的集成与代码清理。

同时感谢 **[ArkSama](https://github.com/ArkSama)**、**[zecoxao](https://github.com/zecoxao)**、**[flatz](https://github.com/flatz)**、**[idlesauce](https://github.com/idlesauce)**、**[buzzer-re](https://github.com/buzzer-re)**、**[Al-Azif](https://github.com/Al-Azif)**、**[Pharaoh2k](https://github.com/Pharaoh2k)**，以及所有贡献代码、测试和修复的朋友。贡献详情请参见[版本历史](https://github.com/EchoStretch/kstuff-ng/releases)。

相关项目：[kstuff-lite](https://github.com/EchoStretch/kstuff-lite)。加密依赖：[BearSSL](https://www.bearssl.org/) 和 [Intel ISA-L Crypto](https://github.com/intel/isa-l_crypto)。

## 许可证

kstuff-ng 采用 [GNU 通用公共许可证 v3.0](LICENSE) 授权。第三方组件保留其各自的许可证和声明。

---

<p align="center">
  <a href="https://github.com/liweili/kstuff-ng-zh/releases/latest">下载最新版 ELF</a> &nbsp; / &nbsp;
  <a href="https://github.com/liweili/kstuff-ng-zh/releases">版本历史</a> &nbsp; / &nbsp;
  <a href="https://github.com/liweili/kstuff-ng-zh/issues">报告问题</a> &nbsp; / &nbsp;
  <a href="https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb">原始 kstuff</a>
</p>
