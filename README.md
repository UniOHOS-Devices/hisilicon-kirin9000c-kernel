**English** | [简体中文](README.zh-CN.md)

# UniOHOS-Devices / hisilicon-kirin9000c-kernel

**Dedicated UniOHOS Pure-Source Kernel Patch Stack, DeviceTree/ACPI Overlays & Out-of-Tree Modules for HiSilicon `Kirin 9000C`**

> **Early Development & Compliance Sanitization Notice**
>
> UniOHOS is currently under **active early development**. Documentation, interfaces, and repository layouts may undergo major breaking changes and are **not yet considered stable**; please understand the risks before testing or relying on any component.
>
> For open-source license, trademark, and compliance reasons, parts of the code, configurations, and paths in these public repositories have been **sanitized, parameterized, or omitted**, and no proprietary firmware or non-public workarounds are included. Developers building on their own hardware will need to review the source and locally configure, revise, or supplement relevant sections to use them properly. Developers and device porters are warmly welcome to join via Issues, Discussions, and Pull Requests to improve the ecosystem together.

> **Legal & Trademark Notice**
>
> **UniOHOS** is an independent, non-profit open-source community dedicated to OpenHarmony ecosystem porting and multi-platform hardware adaptation.
> 1. **Non-Affiliation**: UniOHOS is **NOT** affiliated with, endorsed by, sponsored by, or authorized by Huawei Technologies Co., Ltd., the OpenAtom Foundation, Xiaomi Corporation, Qualcomm Incorporated, MediaTek Inc., Arm Limited, or any device manufacturer. Product and technology names such as `OpenHarmony`, `HarmonyOS`, `Xiaomi`, `HyperOS`, `XRING`, `Snapdragon`, `Dimensity`, and `Arm` are trademarks of their respective owners and are referenced strictly under **Nominative Fair Use** to describe hardware compatibility and interface specifications.
> 2. **Zero Proprietary Binary Hosting**: UniOHOS and UniOHOS-Devices Git repositories host **ONLY** original open-source source code, build recipes, and documentation. **Zero bytes** of proprietary system images, closed-source shared libraries, closed-source kernel modules, trusted applications, proprietary firmware, or commercial packages are stored, hosted, or redistributed.

---

## Scope & License Separation

This repository is strictly licensed under **`GPL-2.0-only`** and physically separated from userspace `Apache-2.0` components in [`UniOHOS-Devices/hisilicon-kirin9000c-bsp`](https://github.com/UniOHOS-Devices/hisilicon-kirin9000c-bsp).

To avoid duplicating full upstream Linux kernel trees, store **only** HarmonyOS/UniOHOS-specific kernel patches, pure-text DeviceTree or ACPI sources/overlays (`.dts`/`.dtsi`/`.asl`), defconfig fragments, and open-source out-of-tree kernel module C sources here, indexing upstream kernel sources by repository URL and commit or tag.

| Directory | Purpose |
| :--- | :--- |
| [`patches/`](patches/) | Ordered kernel patch series (`*.patch`) and config fragments for `Kirin 9000C` HarmonyOS PC bring-up. |
| [`dts/huawei/qingyun-l420x/`](dts/huawei/qingyun-l420x/) | Pure-text DeviceTree and/or ACPI override sources for **Huawei Qingyun L420x**. |
| [`modules/`](modules/) | Open-source `GPL-2.0-only` out-of-tree kernel module sources and Kbuild recipes. |

---

## Related Repositories & Compliance

- **Userspace BSP (`Apache-2.0`)**: [`UniOHOS-Devices/hisilicon-kirin9000c-bsp`](https://github.com/UniOHOS-Devices/hisilicon-kirin9000c-bsp)
- **Kernel ABI/KMI Verification SDK**: [`UniOHOS/gki-sdk`](https://github.com/UniOHOS/gki-sdk)
- **Porting Guidelines & Compliance Policy**: [`DEVICE-GUIDELINES.md`](https://github.com/UniOHOS/.github/blob/main/DEVICE-GUIDELINES.md) | [`LEGAL.md`](https://github.com/UniOHOS/.github/blob/main/LEGAL.md)

Never commit prebuilt kernel images (`Image`), compiled modules (`.ko`), or compiled DeviceTree/ACPI binaries (`.dtb`/`.dtbo`/`.aml`). Every commit must carry a DCO 1.1 `Signed-off-by:` trailer (`git commit -s`).

## License

Licensed under the [GNU General Public License v2.0 only](LICENSE) (`GPL-2.0-only`).
