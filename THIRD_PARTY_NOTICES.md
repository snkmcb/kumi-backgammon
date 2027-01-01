# Third-party notices

The Windows game includes [Kumihimo v0.12.3](https://github.com/animu-sphere/kumihimo/tree/2a354a5d019c81770132a2d6f0960b43a7f0bbd4) core and Vulkan renderer in classic.exe and compiled Kumihimo primitive shaders in shaders/. See licenses/Kumihimo/LICENSE (Apache 2.0) and licenses/Kumihimo/THIRD_PARTY_NOTICES.md in the ZIP. The upstream inventory also describes optional features and fixtures excluded from this build.

The Vulkan SDK 1.4.350.0 [Vulkan headers](https://github.com/KhronosGroup/Vulkan-Headers) including Vulkan-Hpp carry Copyright 2015-2026 The Khronos Group Inc. We use them under Apache 2.0 (see LICENSE). Slang compiles the shaders at build time. The package ships no SDK tools, validation layers, Vulkan loader or driver. The system supplies the Vulkan runtime.

The executable embeds Kumihimo's default fonts, Inter and JetBrains Mono, under the SIL Open Font License 1.1. The ZIP includes the copyright and license texts in `licenses/inter/OFL.txt` and `licenses/jetbrains-mono/OFL.txt`. Kumihimo's builtin shaper uses stb_truetype under the MIT license reproduced in `licenses/Kumihimo/THIRD_PARTY_NOTICES.md`. The controls dialog uses the Windows system font. The Windows package statically links the MSVC Release runtime.
