# YST Community

A local ReShade add-on for Windows x64. Tune the image, compare it with the original, and customize a reticle without leaving the ReShade overlay. This standalone edition includes only the features listed here.

| Panel | Controls |
| --- | --- |
| Image | Brightness, adaptive night lift, shadow lift, saturation and contrast. Neutral, Daylight and Dusk presets. |
| Reticle | Six presets, four shapes, color, size, opacity, outline, offsets, right-mouse visibility and YSTX1 style codes. |
| Display | Frame rate and a button that uses ReShade's screenshot function. |

## Build on Windows

Install Git for Windows, CMake 3.20 or newer and Visual Studio 2022 with Desktop development with C++ and a Windows SDK. Extract the source into a new directory. Run `build.bat` from that directory.

The script downloads [ReShade](https://github.com/crosire/reshade) at the revision pinned in the script and its matching [Dear ImGui](https://github.com/ocornut/imgui) submodule. It compiles the x64 module, runs the tests and stages the result under `build/package`. Keep the generated dependency and build directories out of commits. No SDK files are bundled in this source tree.

## Use

1. Use a permitted non-VR host with full ReShade add-on support. The build targets API 20 and ImGui 19250. Check the game's and server's rules before enabling add-ons.
2. With the game closed, copy `YSTCommunity.addon64` into the configured ReShade add-on directory. Copy `YSTCommunity.fx` into a configured effect search directory, such as `reshade-shaders/Shaders`.
3. Open the ReShade overlay and choose **YST Community**. Try **Daylight** or **Dusk**. **Compare original** temporarily disables this effect and leaves other effects alone. The neutral setting skips the image passes.
4. Use **Save settings** to keep preferences. **Reset all** resets the current controls. Save again to keep the reset. The comparison switch is temporary.
5. To share a reticle, choose **Copy style**. Paste a code in **Style code** and select **Apply code**. Enable **Show reticle** to display it.

If the image panel cannot find the effect, check the effect search path and reload effects. Disable ReShade Performance Mode if uniforms are unavailable. To uninstall, close the game and remove the two files. The optional preference section is named `YST Community`.

## Data handling

The add-on makes no network requests. It reads and writes only its own section through ReShade's configuration API. Copying a style writes to the clipboard on request. Screenshots use the host's configured destination. Build dependencies are fetched only during setup. No accounts, online services, proprietary preset packs, or external server artwork are included.

## Test and contribute

The settings tests work without a game, GPU or ReShade SDK.

```sh
cmake -S . -B build-tests -DBUILD_ADDON=OFF
cmake --build build-tests --config Release
ctest --test-dir build-tests -C Release --output-on-failure
```

For a manual smoke test, reload effects, toggle Compare, try the six reticles, paste a style code, save settings and restart. Confirm that a screenshot is saved only on request. When reporting a problem, include the ReShade version, graphics API and steps to reproduce. Remove personal paths and account information from logs.

## License

The code and shader in this edition are licensed under the GNU General Public License, version 3 only (`GPL-3.0-only`). See [LICENSE](LICENSE). External dependencies retain their own licenses.
