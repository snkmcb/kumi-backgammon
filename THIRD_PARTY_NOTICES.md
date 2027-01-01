# Third-party notices

The optional Windows composition target builds [Kumihimo v0.12.3](https://github.com/animu-sphere/kumihimo/tree/2a354a5d019c81770132a2d6f0960b43a7f0bbd4) under the [Apache License 2.0](https://github.com/animu-sphere/kumihimo/blob/2a354a5d019c81770132a2d6f0960b43a7f0bbd4/LICENSE). It links the core and Vulkan backend and copies compiled primitive shaders into the executable's `shaders/` directory. The source repository does not vendor those files. Review [Kumihimo's notices](https://github.com/animu-sphere/kumihimo/blob/2a354a5d019c81770132a2d6f0960b43a7f0bbd4/THIRD_PARTY_NOTICES.md) and Vulkan SDK redistribution terms before packaging.

When adding third-party material, record its name, version or revision, source URL, license, copyright notices and location in the distribution here. Include any required license and attribution files with the material. Verify the packaged files during the [release review](docs/development/checks.md#release-review).
