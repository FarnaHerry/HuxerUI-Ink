#include <ink/ink.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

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

// Count bitmap draws only in fixtures containing a single brush control.
int ImageCount(const UiTest& ui) {
  const auto snapshot = ui.CaptureSnapshot().ToString();
  int count = 0;
  for (auto pos = snapshot.find("image {"); pos != std::string::npos; pos = snapshot.find("image {", pos + 1)) {
    ++count;
  }
  return count;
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

void TestStyles() {
  for (auto brightness : {ThemeBrightness::Light, ThemeBrightness::Dark}) {
    static ThemeSpec tokens;
    tokens = ink::InkThemeSpec(brightness);
    tokens.shapes.small = 7.0F;
    tokens.motion.reduced_motion = brightness == ThemeBrightness::Dark;
    tokens.motion.fast = 0.17;
    tokens.motion.responsive = SpringSpec{350.0F, 0.95F};
    const Application application([]() -> View {
      return Theme {ink::InkThemeDefinition(tokens), Scope([] {
        const auto& c = tokens.colors;
        const auto& motion = tokens.motion;
        const bool reduced = motion.reduced_motion;
        const auto& tree = UseEnvironment<TreeViewStyle>();
        const auto& menu = UseEnvironment<MenuStyle>();
        const auto& dialog = UseEnvironment<DialogStyle>();
        const auto& sheet = UseEnvironment<BottomSheetStyle>();
        const auto& popup = UseEnvironment<PopupStyle>();
        const auto& nav = UseEnvironment<NavigationBarStyle>();
        Check(tree.focus_indicator == c.secondary && tree.show_indent_guides, "Tree lost Ink guides or focus");
        Check(std::holds_alternative<ImageFill>(tree.background.Get()), "Tree lost its paper background");
        Check(std::holds_alternative<LinearGradient>(UseEnvironment<ProgressBarStyle>().indicator.Get()),
              "Native progress bar lost its ink gradient");
        Check(tree.item_corner_radii == CornerRadii{7.0F} &&
              tree.item_corner_radii == UseEnvironment<SelectStyle>().item_corner_radii &&
              tree.item_corner_radii == UseEnvironment<ComboBoxStyle>().item_corner_radii &&
              tree.item_corner_radii == menu.item_corner_radii, "Row highlight shapes diverged");
        Check(menu.maximum_height == 320.0F && menu.motion == popup.motion, "Incorrect menu limits or motion");
        Check(UseEnvironment<SpinBoxStyle>().pressed_button_foreground == c.secondary &&
              UseEnvironment<RefreshBoxStyle>().indicator == UseEnvironment<ProgressCircleStyle>() &&
              UseEnvironment<BreadcrumbStyle>().separator_color == c.secondary, "Missing control styles");
        Check(nav.surface.border == Border::Top(UseEnvironment<DividerStyle>().color) &&
              nav.selected_content == c.secondary && UseEnvironment<NavigationPaneStyle>().selected_content == c.secondary,
              "Missing navigation colors or border");
        const auto seal = ink::SealStyle(tokens);
        Check(seal.background && seal.background->border_color == c.secondary &&
              seal.foreground == c.on_secondary_container, "Inline seal lost its palette");
        Check(tree.disclosure_motion.duration == (reduced ? 0.0 : motion.fast), "Wrong disclosure timing");
        const AnimationSpec selection = reduced ? AnimationSpec{SnapSpec{}} : AnimationSpec{motion.responsive};
        Check(nav.selection_animation == selection && UseEnvironment<SwitchStyle>().motion == selection &&
              UseEnvironment<TabsStyle>().indicator_motion == selection &&
              UseEnvironment<SegmentedButtonStyle>().selection_animation == selection, "Wrong selection timing");
        Check(dialog.motion.has_value() == !reduced && popup.motion.has_value() == !reduced &&
              dialog.scrim_motion.has_value() == !reduced && sheet.scrim_motion == dialog.scrim_motion &&
              UseEnvironment<ToastStyle>().motion.has_value() == !reduced &&
              UseEnvironment<SnackBarStyle>().motion.has_value() == !reduced &&
              UseEnvironment<DrawerStyle>().motion.has_value() == !reduced, "Wrong presentation motion");
        if (reduced) {
          Check(std::holds_alternative<SnapSpec>(sheet.enter) && std::holds_alternative<SnapSpec>(sheet.exit) &&
                sheet.settle_motion == AnimationSpec{SnapSpec{}} &&
                menu.item_indication.press && std::holds_alternative<SnapSpec>(menu.item_indication.press->enter) &&
                UseEnvironment<ProgressBarStyle>().animation_duration == 0 &&
                UseEnvironment<TextFieldStyle>().caret_blink_interval == 0, "Reduced motion ignored");
        }
        return Text(AttributedText{TextSpan("Ink").Style(seal)}).LineHeight(LineHeight::Multiple(1.6F));
      })};
    }, {.show_debug_overlay = false});
    UiTest ui(application);
    Check(ui.Find(UiSelector::Text("Ink")).Exists(), "Missing styled text");
  }
}

void TestUnderline() {
  static State<bool> multiline;
  const Application application([]() -> View {
    multiline = UseState(true);
    return ink::InkTheme(Text(multiline ? "Ink\nPaper" : "Ink")
        .LineHeight(LineHeight::Multiple(1.6F)).With(Padding(8.0F), ink::BrushUnderline{}));
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  Check(ImageCount(ui) == 2, "Expected one stroke under each line");
  multiline = false;
  ui.Pump();
  Check(ImageCount(ui) == 1, "Underline retained a removed line");
}

void TestTree() {
  static State<bool> expanded;
  static State<int> selected;
  const Application application([]() -> View {
    expanded = UseState(true);
    selected = UseState(0);
    return ink::InkTheme(TreeView<int>({0}, [](int i) {
      return Text(i ? "Ink" : "Materials").With(ink::BrushTreeItem{i == selected}).Key(i);
    }, [](int i) {
      return TreeItemInfo{.label = i ? "Ink" : "Materials", .expandable = !i, .expanded = !i && expanded,
                          .selected = i == selected};
    }).Children([](int) { return std::vector<int>{1}; })
        .Disclosure([](bool open) { return Text(open ? "-" : "+").Key("disclosure"); })
        .ExpandOnSingleClick()
        .OnExpandedChanged([](int, bool open) { expanded = open; })
        .OnSelectionChanged([](int i, bool on) { if (on) selected = i; }));
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  auto leaf = ui.Find(UiSelector::Text("Ink"));
  leaf.Tap();
  ui.Pump();
  Check(selected == 1, "Tree selection failed");
  ui.PumpAndSettle();
  Check(ImageCount(ui) == 2, "Tree must paint paper and a single selected wash");
  ui.Find(UiSelector::Key("disclosure")).Tap();
  ui.Pump();
  Check(!leaf.Exists() && selected == 1, "Disclosure changed selection or failed to collapse");
  ui.PumpAndSettle();
  Check(ImageCount(ui) == 1, "Collapsed tree kept the hidden selection wash");
  ui.Find(UiSelector::Text("Materials")).Tap();
  ui.Pump();
  Check(leaf.Exists(), "Single click did not expand the tree");
}

void TestRange() {
  static State<float> start;
  static State<float> end;
  const Application application([]() -> View {
    start = UseState(20.0F);
    end = UseState(40.0F);
    return ink::InkTheme(Column {
      ink::BrushRangeSlider(start, end).Range(10, 50).Step(5).MinSeparation(10)
          .StartLabel("Start").EndLabel("End")
          .OnChanged([](float low, float high) { start = low; end = high; }).Key("pair"),
    });
  }, {.show_debug_overlay = false});
  UiTest ui(application);
  const auto low = ui.FindSemantics(UiSemanticSelector::Label("Start"));
  const auto high = ui.FindSemantics(UiSemanticSelector::Label("End"));
  Check(low.One().range.value().current == 20 && high.One().range.value().current == 40, "Range handles lost semantics");
  Check(ImageCount(ui) == 4, "Expected a track, active stroke and two brush handles");
  ui.Find(UiSelector::Key("pair")).Tap();
  ui.Pump();
  Check(end - start == 10 && low.One().range.value().current == start && high.One().range.value().current == end,
        "Range interaction lost a handle or step");
  start = 37;
  end = 40;
  ui.PumpAndSettle();
  Check(high.One().range.value().current == 47 && ImageCount(ui) == 4, "Minimum separation lost a brush handle");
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
  Check(ImageCount(ui) == 2, "Progress must paint a track and stroke");
  value = 1.25F;
  ui.Pump();
  Check(progress.One().range.value().current == 1, "Overflow was not clamped");
  value = -0.25F;
  ui.Pump();
  Check(progress.One().range.value().current == 0, "Underflow was not clamped");
  Check(ImageCount(ui) == 1, "Progress kept a stale stroke at zero");
  value = std::numeric_limits<float>::quiet_NaN();
  ui.Pump();
  Check(progress.One().range.value().current == 0, "NaN was not normalized");
}

} // namespace

int main() {
  try {
    TestTheme();
    TestCustomInk();
    TestStyles();
    TestUnderline();
    TestTree();
    TestRange();
    TestIndicators();
    TestDialog();
    TestProgress();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
