# Build Electro Six

The tagged source includes the Electro Six implementation and the prepared Elixir base. The starting revision is recorded in [UPSTREAM_REVISION](../Firmware/elixir-six-release-upstream/UPSTREAM_REVISION).

## Host tests

From the repository root, use Python 3.9 or later with Pillow and Clang on `PATH`.

```sh
python3 Firmware/electro-six-release/generate_host_assets.py
python3 Firmware/electro-six-release/check.py --integration
```

## FM-1 package

Use a Pillow build with libraqm and the JieLi Linux x86-64 toolchain. On macOS, the upstream builder uses Docker with Linux AMD64 support. Set `JIELI_TOOLCHAIN` to the extracted toolchain directory and `AC79_SDK` to the SDK checkout at `d179b4484759423312073f5fbb232501aa491047`. [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK)

Place the toolchain archive at `Firmware/build-tools/downloads/jieli-toolchain.tar.xz` so the builder can include its checksum in the metadata. The archive used for v0.19.0 had SHA-256 `a1545cddbc451a06bac43eb5cd96d831470c42a97c5c0b1f98879a20fc7647bd`. If Docker is running with a different context, set `DOCKER_CONTEXT` explicitly.

```sh
python3 Firmware/electro-six-release/build_firmware.py
```

The packaged firmware, checksums and test results are written under `Firmware/Releases/<version>`.
