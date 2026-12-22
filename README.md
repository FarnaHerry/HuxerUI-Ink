# HuxerUI-Ink

Ink is an independently maintained theme for HuxerUI with light and dark palettes, paper surfaces, dry-brush edges and cinnabar accents.
It uses the public Huxer Design and drawing APIs from [HuxerUI revision 80d324a7](https://github.com/HuxerUI/HuxerUI/tree/80d324a7a001f5ceff7b87961d4c4a60a6349e5d).
Older SDKs with the same 0.8.0 version string may lack these APIs.

## Preview

Both screenshots show the Basics page running on Linux. Select an image to view it at full size.

| Light | Dark |
| :---: | :---: |
| [![Ink controls on light paper](docs/images/ink-light.png)](docs/images/ink-light.png) | [![Ink controls on dark paper](docs/images/ink-dark.png)](docs/images/ink-dark.png) |

## Try the gallery

Clone the repository and run the [preview](examples/preview/src/app.cpp) with mcpp and its Linux toolchain.

```sh
git clone https://github.com/FarnaHerry/HuxerUI-Ink.git
cd HuxerUI-Ink/examples/preview
mcpp run
```

Use the top-right controls to switch appearances across three pages.

- **Basics** shows actions, editors, toggles, tabs, chips, selection and a slider linked to brush progress.
- **More** shows a spin box, tag suggestions, range selection, disabled and indeterminate states, and date and time pickers.
- **Overlays** demonstrates a confirmation dialog, bottom sheet, anchored popup, menu, toast and undo action.

Choose Clear on the first page to open the same confirmation dialog used by the menu.
The example keeps draft and saved titles in memory for the current session.
English is the fallback language. On Linux, use `LANGUAGE=zh_CN mcpp run` for the Chinese gallery.

## Add Ink to an application

For CMake 3.20 and C++20, add Ink after creating the HuxerUI application target.
Adjust the path to your checkout.

```cmake
huxerui_use_library(my_app
        TARGET Ink::Ink
        PATH "${CMAKE_CURRENT_SOURCE_DIR}/../HuxerUI-Ink"
)
```

For mcpp and C++23, add the local package to the application's dependencies.
Keep any direct framework dependency on the same revision as Ink.

```toml
[dependencies]
Ink = { path = "../HuxerUI-Ink" }
huxerui.huxerui = { git = "https://github.com/HuxerUI/HuxerUI.git", rev = "80d324a7a001f5ceff7b87961d4c4a60a6349e5d" }
```

Use `import Ink;` in a module consumer. It re-exports `huxerui`.
The same [public API](include/ink/ink.h) is available through headers.

```cpp
#include <huxerui/huxerui.h>
#include <ink/ink.h>

using namespace huxerui;

View App() {
  return ink::InkTheme(Scope([] {
    const auto& theme = UseTheme();
    auto value = UseState(0.65F);
    return Column {
      ink::Heading("Ink density"),
      ink::BrushSlider(value).OnChanged([value](float next) { value = next; }),
      ink::BrushProgress(value),
      Button("Reset").OnClick([value] { value = 0.65F; }).With(ink::Outlined{}),
    }.With(
        Padding(24.0F),
        Spacing(16.0F),
        CrossAlign(CrossAxisAlignment::Stretch),
        Background(theme.colors.background)
    );
  }));
}
```

`InkTheme` follows the window's system appearance by default.
Pass `ThemeBrightness::Light` or `ThemeBrightness::Dark` as the second argument to select a fixed palette.
Read `UseTheme()` inside a child scope or composable so the new tokens are in scope.
The application chooses which surface paints the paper background.
No application hook, platform adapter or bundled texture is required.

## Style controls

Ink styles standard controls through the inherited theme, including paper surfaces for dialogs, sheets, menus, select lists and completion popups.
Create presentation handles with `UseDialog()`, `UseMenu()`, `UseToast()` and the other built-in hooks inside the themed scope so they capture the Ink styles.
For custom `UsePopup()` content, apply `UseEnvironment<MenuStyle>().surface` to the popup container.
Other controls inherit an opaque Huxer theme built with the same tokens.
The theme caches up to 48 immutable brush bitmaps per thread.

Four optional factories add ink edges and washes behind native controls.
They return the original HuxerUI control types, keeping focus, gestures, semantics and typed events.
Supply the bounds directly to `BrushSlider` so its texture and native input share one range.
Changing the range later with `.Range()` only updates the native track.

```cpp
auto sync = UseState(true);
auto guides = UseState(false);
auto spread = UseState(false);
auto size = UseState(18.0F);
return Column {
  ink::BrushSwitch("Sync", sync).OnChanged([sync](bool next) { sync = next; }),
  ink::BrushCheckbox("Guides", guides).OnChanged([guides](bool next) { guides = next; }),
  ink::BrushRadioButton("Single", !spread).OnChanged([spread](bool next) { spread = !next; }),
  ink::BrushRadioButton("Spread", spread).OnChanged([spread](bool next) { spread = next; }),
  ink::BrushSlider(size, 8.0F, 48.0F).Step(1.0F).OnChanged([size](float next) { size = next; }),
};
```

- Apply `ink::Outlined{}` to a secondary button.
- Use `ink::Heading` for a serif title. Pass a `FontFamily` to select a specific face. Glyph coverage and fallback depend on the host fonts.
- Use `ink::BrushProgress` for a determinate stroke with native progress semantics. It clamps the fraction to the unit interval and maps NaN to zero.
- Customize tokens before constructing the definition. The primary color and its foreground form a contrast pair.

```cpp
auto tokens = ink::InkThemeSpec(ThemeBrightness::Light);
tokens.colors.primary = Color::Rgb(24, 68, 92);
return Theme {ink::InkThemeDefinition(tokens), Content()};
```

## CMake builds and tests

Set `HUXERUI_HOME` to a compatible framework source checkout or SDK with the testing component.
Run these commands from the repository root with Ninja installed.

```sh
cmake -S examples/preview -B build/preview -G Ninja -DHUXERUI_HOME="$HUXERUI_HOME"
cmake --build build/preview --target example_ink
./build/preview/example_ink

cmake -S . -B build/tests -G Ninja -DHUXERUI_HOME="$HUXERUI_HOME" -DINK_BUILD_TESTS=ON
cmake --build build/tests --target ink_tests
ctest --test-dir build/tests --output-on-failure
```

## License

[MIT](LICENSE)
