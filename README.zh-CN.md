[English](README.md) | **简体中文**

# UniOHOS-Devices / hisilicon-kirin9000c-kernel

**海思 `Kirin 9000C` 芯片平台 UniOHOS 纯源码内核补丁栈、设备树/ACPI 与树外模块仓**

> **开发阶段、合规脱敏说明与共建邀请**
>
> 当前项目仍处于**早期积极完善阶段**，相关文档、接口与仓库结构后续可能会发生重大变更，暂不具备生产稳定性，使用前请充分知悉相关风险。
>
> 同时，出于开源许可证、第三方商标与合规性考虑，公开仓库中的部分代码、配置与路径已作**脱敏、参数化或裁剪处理**，不包含任何闭源固件或不适合公开托管的内容；开发者在自有设备上构建或适配时，需结合自身环境阅读相关代码并自行修订、配置或补充后方可正常使用。十分欢迎各位开发者通过 Issue、Discussions 与 Pull Request 积极加入 UniOHOS，一起完善各模块与更多机型支持。

> **法律与商标非官方免责声明**
>
> **UniOHOS** 是面向鸿蒙生态移植开发与多硬件平台适配的独立非营利开源技术社区。
> 1. **非官方声明**：本社区与华为技术有限公司（Huawei）、开放原子开源基金会（OpenAtom Foundation）、小米科技有限责任公司（Xiaomi）、高通（Qualcomm）、联发科（MediaTek）、Arm Limited 或任何终端制造商**均无隶属、合作、授权或官方背书关系**。文档中提及的 `OpenHarmony`、`HarmonyOS`、`鸿蒙`、`Xiaomi`、`HyperOS`、`XRING`、`玄戒`、`Snapdragon`、`Dimensity` 等名称均为各自权利人的商标，此处仅依据商标法「指示性合理使用（Nominative Fair Use）」原则客观描述兼容硬件与接口规格。
> 2. **零专有二进制托管原则**：`UniOHOS` 与 `UniOHOS-Devices` 旗下所有 Git 源码仓库仅存放原创开源代码、构建配方与文档；**绝不存储、托管或再分发任何提取自商业零售设备的专有系统镜像、闭源动态库、闭源内核模块、可信应用、闭源固件或商业应用包**。

---

## 仓库职责与协议隔离

本仓库严格采用 **`GPL-2.0-only`** 开源协议，与用户态 `Apache-2.0` 仓库 [`UniOHOS-Devices/hisilicon-kirin9000c-bsp`](https://github.com/UniOHOS-Devices/hisilicon-kirin9000c-bsp) 物理隔离。

为避免重复冗余上游完整 Linux 内核树，本仓**仅存放**面向鸿蒙/UniOHOS 适配的内核补丁（`.patch`）、纯文本设备树或 ACPI 源码覆盖层（`.dts`/`.dtsi`/`.asl`）、配置片段以及开源树外内核模块 C 源码，并在文档中记录所基于的上游开源内核仓库与提交基线。

| 目录 | 职责说明 |
| :--- | :--- |
| [`patches/`](patches/README.zh-CN.md) | 按序编号的 `Kirin 9000C` 鸿蒙 PC 适配内核补丁集与内核配置片段。 |
| [`dts/huawei/qingyun-l420x/`](dts/huawei/qingyun-l420x/README.zh-CN.md) | **华为擎云 L420x** 的纯文本设备树与 ACPI 覆盖层源码。 |
| [`modules/`](modules/README.zh-CN.md) | 开源 `GPL-2.0-only` 树外内核模块源码与构建规则。 |

---

## 关联仓库与贡献规范

- **配套用户态 BSP 仓（`Apache-2.0`）**：[`UniOHOS-Devices/hisilicon-kirin9000c-bsp`](https://github.com/UniOHOS-Devices/hisilicon-kirin9000c-bsp)
- **内核 ABI/KMI 检查工具箱**：[`UniOHOS/gki-sdk`](https://github.com/UniOHOS/gki-sdk)
- **移植指南与开源合规准则**：[`DEVICE-GUIDELINES.zh-CN.md`](https://github.com/UniOHOS/.github/blob/main/DEVICE-GUIDELINES.zh-CN.md) | [`LEGAL.zh-CN.md`](https://github.com/UniOHOS/.github/blob/main/LEGAL.zh-CN.md)

严禁提交任何预编译内核镜像（`Image`）、编译产物（`.ko`）或编译后的设备树/ACPI 二进制（`.dtb`/`.dtbo`/`.aml`）。每次提交均须附带 DCO 1.1 `Signed-off-by:` 签名（`git commit -s`）。

## 开源许可

本仓库采用 [GNU General Public License v2.0 only](LICENSE)（`GPL-2.0-only`）开源发布。
