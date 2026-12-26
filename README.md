# HuxerUI-Ink

Ink is an independently maintained theme for HuxerUI with light and dark palettes, paper surfaces, dry-brush edges and cinnabar accents.
The mcpp builds use [HuxerUI revision 04772170](https://github.com/HuxerUI/HuxerUI/tree/04772170e202ecf8aa80b0550edc850df242a36d).
For CMake, the library and gallery have also been tested with the Linux 0.9.6 SDK. The 0.8.0 SDK lacks the new theme and paint APIs.

## Preview

[Explore Ink on GitHub Pages](https://farnaherry.github.io/HuxerUI-Ink/) or [open the WebAssembly gallery directly](https://farnaherry.github.io/HuxerUI-Ink/preview/).

[Download the example](https://github.com/FarnaHerry/HuxerUI-Ink/releases/latest) for Windows, Linux, Android or Web. macOS and iOS Simulator builds are added separately when available. The website follows your system appearance until you select a light or dark theme.

The Studio page paints a [landscape](examples/preview/src/landscape.cpp) with the active theme. These screenshots show the Linux preview with two different ink settings.

| Light · Carbon | Dark · Pine |
| :---: | :---: |
| [![Studio with carbon ink on light paper](docs/images/studio-light.png)](docs/images/studio-light.png) | [![Studio with pine ink on dark paper](docs/images/studio-dark.png)](docs/images/studio-dark.png) |

## Try the gallery

Run the [preview](examples/preview/src/app.cpp) from the repository root with mcpp and its Linux toolchain.

```sh
git clone https://github.com/FarnaHerry/HuxerUI-Ink.git
cd HuxerUI-Ink
mcpp run -p example_ink
```

You can also run `mcpp run` inside `examples/preview`. English is the fallback language.
For Chinese on Linux, run `LANGUAGE=zh_CN mcpp run -p example_ink` from the root.

The desktop preview combines navigation and appearance controls in a custom title bar. Drag the logo or empty space to move the window. The title bar stays visible as you scroll.
In narrow windows the tabs move to a second row and the sun or moon button switches the theme. Web and mobile use a regular application header.

- **Studio** lets you change the pigment, adjust ink density, edit the inscription and toggle the seal. The pigment and reduced-motion setting apply throughout the gallery. Select **Try controls** to see the same title and density in Basics.
- **Basics** shows actions, editors, toggles, tabs, chips, selection and a slider linked to brush progress.
- **More** shows numeric input, suggestions, range selection, progress and pickers. Select a material in the tree to change the breadcrumb and inline seal. Drag the seal to the drop area or drop plain text from another app on supported hosts.
- **Overlays** demonstrates a confirmation dialog, bottom sheet, anchored popup, scrollable menu, toast and undo action.
- **Icons** previews all 12 SVGs at 16, 24, 32 or 48 px in the current theme color or cinnabar. Filter by category, localized name or C++ name. Click an icon to copy its full C++ name on hosts with clipboard support.

Choose **Clear** in Basics to open the same confirmation dialog used by the menu.
See the controls on [light paper](docs/images/ink-light.png) or [dark paper](docs/images/ink-dark.png).
The example keeps draft and saved titles in memory for the current session.

## Build the website

The [Astro site](site) embeds the same C++ gallery as the desktop app. On Linux, set `HUXERUI_HOME` to the extracted HuxerUI 0.9.6 SDK and activate Emscripten 6.0.13. Run these commands from the repository root with CMake, Ninja and Node.js 24 installed.

```sh
emcmake cmake -S examples/preview -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/web --target example_ink
npm ci --prefix site
npm run dev --prefix site
```

Open `/HuxerUI-Ink/` on the local server. After changing the C++ gallery, rebuild it and restart the dev server. The [Pages workflow](.github/workflows/pages.yml) runs the production build and publishes `site/dist` on pushes to `main`.

The platform icons are checked in. To regenerate them from the [brush circle](examples/preview/resources/images/circle.svg), run `node examples/preview/tools/icons.mjs` with ImageMagick 7 installed.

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
huxerui.huxerui = { git = "https://github.com/HuxerUI/HuxerUI.git", rev = "04772170e202ecf8aa80b0550edc850df242a36d" }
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

## Ink icons

[![Ink icon gallery in dark mode](docs/images/ink-icons.png)](docs/images/ink-icons.png)

The [24 × 24 SVG sources](resources/images) ship with the library. Both mcpp and CMake compile them into the application's HuxerUI resource package. Use `import Ink;` or include `<ink/ink.h>` to access the `ink::icons` image keys.

| Group | Names |
| --- | --- |
| Actions | `search`, `back`, `reset`, `close` |
| UI | `settings`, `check`, `sun`, `moon` |
| Art | `brush`, `seal`, `mountain`, `bamboo` |

Controls apply their own tint. Use `.Tint()` on a standalone image.

```cpp
auto query = UseState(TextEditingValue{});
return Row {
  Image(ink::icons::brush).Tint(UseTheme().colors.primary)
      .With(Frame{.width = 32.0F, .height = 32.0F}),
  TextField(query).LeadingIcon(ink::icons::search)
      .OnChanged([query](const TextEditingValue& value) { query = value; })
      .With(Grow()),
  IconButton(ink::icons::reset, "Clear search")
      .OnClick([query] { query = TextEditingValue{}; }),
}.With(Spacing(12.0F), CrossAlign(CrossAxisAlignment::Center));
```

## Style controls

Ink styles standard controls through the inherited theme, including paper surfaces for dialogs, sheets, menus, select lists and completion popups.
Create presentation handles with `UseDialog()`, `UseMenu()`, `UseToast()` and the other built-in hooks inside the themed scope so they capture the Ink styles.
For custom `UsePopup()` content, apply `UseEnvironment<MenuStyle>().surface` to the popup container.
Tree rows, suggestions, choices and menus share the small corner radius. Trees show indent guides by default. Use `.ShowIndentGuides(false)` to hide them. Menus scroll above 320 logical pixels unless `MenuOptions::max_height` overrides the limit.
Navigation bars, panes and drawers use paper surfaces. The scroll bar, breadcrumbs, spin buttons and refresh indicator follow the palette.
Set `tokens.motion.reduced_motion = true` before calling `InkThemeDefinition` to disable animated feedback, selection and presentation transitions.
The theme caches up to 48 immutable brush bitmaps per thread.

Five optional factories add ink edges and washes behind native controls.
They return the original HuxerUI control types, keeping focus, gestures, semantics and typed events.
Supply the bounds directly to `BrushSlider` so its texture and native input share one range.
Changing the range later with `.Range()` only updates the native track.
`BrushRangeSlider` follows the two laid-out handles, so it also supports `.Range()` and `.MinSeparation()` after construction.

```cpp
auto sync = UseState(true);
auto guides = UseState(false);
auto spread = UseState(false);
auto size = UseState(18.0F);
auto low = UseState(12.0F);
auto high = UseState(36.0F);
return Column {
  ink::BrushSwitch("Sync", sync).OnChanged([sync](bool next) { sync = next; }),
  ink::BrushCheckbox("Guides", guides).OnChanged([guides](bool next) { guides = next; }),
  ink::BrushRadioButton("Single", !spread).OnChanged([spread](bool next) { spread = !next; }),
  ink::BrushRadioButton("Spread", spread).OnChanged([spread](bool next) { spread = next; }),
  ink::BrushSlider(size, 8.0F, 48.0F).Step(1.0F).OnChanged([size](float next) { size = next; }),
  ink::BrushRangeSlider(low, high).Range(8.0F, 48.0F).MinSeparation(2.0F)
      .OnChanged([low, high](float a, float b) { low = a; high = b; }),
};
```

- Apply `ink::Outlined{}` to a secondary button.
- Use `ink::Heading` for a serif title. Pass a `FontFamily` to select a specific face. Glyph coverage and fallback depend on the host fonts.
- Use `TextSpan("Ink").Style(ink::SealStyle(UseTheme()))` in an `AttributedText` paragraph for a cinnabar seal. Allow space around the span for its painted outline.
- Apply `ink::BrushUnderline{}` to a `Text` view to underline its visible lines. The stroke follows wrapping, alignment and line height.
- Use `ink::BrushProgress` for a determinate stroke with native progress semantics. It clamps the fraction to the unit interval and maps NaN to zero.
- Customize tokens before constructing the definition. The primary color and its foreground form a contrast pair.

```cpp
auto tokens = ink::InkThemeSpec(ThemeBrightness::Light);
tokens.colors.primary = Color::Rgb(24, 68, 92);
return Theme {ink::InkThemeDefinition(tokens), Content()};
```

## Builds and tests

The mcpp workspace contains the Ink library and the preview app. Run these commands from the repository root.

```sh
mcpp build               # Ink library
mcpp build --workspace   # Library and preview
mcpp test                # Windowless interaction tests
```

The preview uses `import Ink;` with mcpp and the public headers with CMake.
The mcpp test build enables HuxerUI’s `testing` feature through a development dependency.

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
