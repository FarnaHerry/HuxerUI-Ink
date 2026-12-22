#include <ink/ink.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <variant>

#include <huxerui/huxerui.h>
#include <huxerui/testing/ui_test.h>

namespace {

using namespace huxerui;
using namespace huxerui::testing;

void Check(bool condition, const char* reason) {
  if (!condition) {
    throw std::runtime_error(reason);
  }
}

Bitmap ButtonInk() {
  const auto& style = UseEnvironment<ButtonStyle>();
  return std::get<Bitmap>(std::get<ImageFill>(style.normal.background.value().Get()).source);
}

void TestTheme() {
  const auto light = ink::InkThemeSpec();
  const auto dark = ink::InkThemeSpec(ThemeBrightness::Dark);
  Check(light.colors.background.red > light.colors.primary.red, "Light ink must be darker than paper");
  Check(dark.colors.background.red < dark.colors.primary.red, "Dark ink must be lighter than paper");

  static State<bool> night;
  static State<bool> selected;
  static Bitmap stroke;
  static ThemeSpec observed;
  const Application application([]() -> View {
    night = UseState(false);
    selected = UseState(false);
    return ink::InkTheme(
        Scope([] {
          observed = UseTheme();
          stroke = ButtonInk();
          Check(UseEnvironment<SliderStyle>().thumb == observed.colors.secondary, "Slider lost its seal color");
          return Column {
            ink::Heading("Ink"),
            Button("Toggle").OnClick([] { night = !night; }).Key("toggle"),
            Button("Disabled").With(Enabled(false)).Key("disabled"),
            ink::BrushSwitch("Select", selected).OnChanged([](bool next) { selected = next; }).Key("check"),
            Button("Cancel").With(ink::Outlined{}).Key("cancel"),
          };
        }),
        night ? ThemeBrightness::Dark : ThemeBrightness::Light
    );
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  Check(observed.brightness == ThemeBrightness::Light, "Unexpected initial appearance");
  Check(stroke.PixelWidth() > 0, "Missing brush texture");
  const Bitmap first = stroke;
  Check(!ui.Find(UiSelector::Key("disabled")).One().enabled, "Theme enabled a disabled button");
  ui.Find(UiSelector::Key("check")).Tap();
  ui.Pump();
  Check(selected, "Switch lost its change event");
  ui.Find(UiSelector::Key("toggle")).Tap();
  ui.Pump();
  Check(observed.brightness == ThemeBrightness::Dark && stroke != first, "Dark brush did not replace light brush");
  Check(selected, "Changing theme lost the controlled selection");
  ui.Find(UiSelector::Key("toggle")).Tap();
  ui.Pump();
  Check(stroke == first, "Recomposition allocated a new copy of the same brush");
}

void TestCustomInk() {
  static auto tokens = ink::InkThemeSpec();
  tokens.colors.primary = Color::Rgb(24, 68, 92);
  static Bitmap stroke;
  const Application application([]() -> View {
    return Theme {
      ink::InkThemeDefinition(tokens),
      Scope([] {
        stroke = ButtonInk();
        return Button("Custom");
      }),
    };
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  const auto pixels = stroke.Pixels();
  const auto center = (stroke.PixelHeight() / 2 * stroke.PixelWidth() + stroke.PixelWidth() / 2) * 4;
  Check(pixels[center] == std::byte{24} && pixels[center + 1] == std::byte{68} &&
        pixels[center + 2] == std::byte{92}, "Button ignored the custom primary color");
  Check(pixels[3] == std::byte{0} && pixels[center + 3] > std::byte{230}, "Missing edge or label coverage");
}

void TestIndicators() {
  static State<bool> selected;
  static State<float> value;
  const Application application([]() -> View {
    selected = UseState(false);
    value = UseState(10.0F);
    return ink::InkTheme(
        Scope([] {
          const auto& surface = UseEnvironment<IconButtonStyle>().normal;
          const auto& square = std::get<Bitmap>(std::get<ImageFill>(surface.background.value().Get()).source);
          const auto center = (square.PixelHeight() / 2 * square.PixelWidth() + square.PixelWidth() / 2) * 4;
          Check(square.Pixels()[center + 3] == std::byte{0}, "Outline covered the center of the square");
          const auto& toggle = UseEnvironment<SwitchStyle>();
          Check(toggle.unchecked_thumb.red > 0.7F, "Dark switch lost the contrast of its inactive thumb");
          return Column {
            ink::BrushRadioButton("Paper", selected).OnChanged([](bool next) { selected = next; }).Key("choice"),
            ink::BrushSlider(value, 10, 50)
                .Step(5)
                .OnChanged([](float next) { value = next; })
                .Key("slider"),
            ink::BrushSwitch("Locked", false).With(Enabled(false)).Key("locked"),
          };
        }),
        ThemeBrightness::Dark
    );
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  Check(!ui.Find(UiSelector::Key("locked")).One().enabled, "Ink switch lost its disabled state");
  ui.Find(UiSelector::Key("choice")).Tap();
  ui.Pump();
  Check(selected, "Radio selection was not delivered");
  ui.Find(UiSelector::Key("slider")).Tap();
  ui.Pump();
  Check(value == 30.0F, "Native track midpoint no longer matches the brush");
  const auto slider = ui.FindSemantics(UiSemanticSelector::Role(SemanticRole::Slider)).One();
  Check(slider.range && slider.range->current == 30 && slider.range->step == 5, "Slider lost its range or step");
}

void TestDialog() {
  static bool confirmed = false;
  const Application application([]() -> View {
    return ink::InkTheme(Scope([] {
      const auto dialog = UseDialog();
      const auto& style = UseEnvironment<DialogStyle>();
      Check(std::holds_alternative<ImageFill>(style.positive_action_background.Get()), "Missing dialog brush");
      Check(std::holds_alternative<ImageFill>(style.surface.background.value().Get()), "Missing paper surface");
      return Button("Open").OnClick([dialog] {
        dialog.Show("Ink", "Clear the title?", "Clear", "Cancel", [] { confirmed = true; });
      });
    }));
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  const auto choose = [&](const char* action) {
    ui.Find(UiSelector::Text("Open")).Tap();
    ui.PumpAndSettle();
    ui.Find(UiSelector::Text(action)).Tap();
    ui.PumpAndSettle();
  };
  choose("Cancel");
  Check(!confirmed, "Dismissal fired the positive action");
  choose("Clear");
  Check(confirmed, "Dialog action was not delivered");
}

void TestProgress() {
  static State<float> value;
  const Application application([]() -> View {
    value = UseState(0.625F);
    return ink::InkTheme(ink::BrushProgress(value));
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  const auto progress = ui.FindSemantics(UiSemanticSelector::Role(SemanticRole::ProgressIndicator));
  Check(progress.One().range.value().current == 0.625, "Progress lost its accessible value");
  value = 1.25F;
  ui.Pump();
  Check(progress.One().range.value().current == 1, "Overflow was not clamped");
  value = -0.25F;
  ui.Pump();
  Check(progress.One().range.value().current == 0, "Underflow was not clamped");
  value = std::numeric_limits<float>::quiet_NaN();
  ui.Pump();
  Check(progress.One().range.value().current == 0, "NaN was not normalized");
}

} // namespace

int main() {
  try {
    TestTheme();
    TestCustomInk();
    TestIndicators();
    TestDialog();
    TestProgress();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
