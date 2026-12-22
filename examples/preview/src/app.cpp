#include <huxerui/huxerui.h>
#include <ink/ink.h>

#include <app_resources.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace huxerui;

namespace {

namespace labels = app::strings;

View Pair(bool wide, View left, View right) {
  if (!wide) {
    return Column {
      std::move(left),
      Divider(),
      std::move(right),
    }.With(Spacing(22.0F), CrossAlign(CrossAxisAlignment::Stretch));
  }
  return Row {
    std::move(left).With(Grow()),
    Divider(Axis::Vertical),
    std::move(right).With(Grow()),
  }.With(Spacing(36.0F), CrossAlign(CrossAxisAlignment::Stretch));
}

View Section(StringVariant title, const FontFamily& family, View content) {
  return Column {
    ink::Heading(title, family),
    std::move(content),
  }.With(Spacing(18.0F), CrossAlign(CrossAxisAlignment::Stretch));
}

[[huxerui::composable]]
View MoreControls(bool wide, FontFamily family) {
  auto size = UseState(18.0);
  auto start = UseState(0.25F);
  auto end = UseState(0.80F);
  auto query = UseState(TextEditingValue{});
  auto date = UseState(std::chrono::year{2026} / std::chrono::December / 21);
  auto time = UseState(std::chrono::minutes{9 * 60 + 30});
  std::vector<std::string> matches;
  for (const auto& tag : {labels::tag_ink, labels::tag_paper, labels::tag_seal}) {
    auto name = UseString(tag);
    if (name.find(query->text) != std::string::npos) {
      matches.push_back(std::move(name));
    }
  }
  const auto stretch = CrossAlign(CrossAxisAlignment::Stretch);
  auto editors = Column {
    Row {
      SpinBox(size)
          .Range(8.0, 48.0)
          .Step(1.0)
          .Decimals(0)
          .Suffix("px")
          .OnChanged([size](double next) { size = next; })
          .With(Frame{.width = 144.0F}),
      Text(labels::sizes).Style({Font::FromFamily(family, static_cast<float>(size)), UseTheme().colors.primary}),
    }.With(Spacing(12.0F), CrossAlign(CrossAxisAlignment::Center)),
    ComboBox(query, matches)
        .Placeholder(labels::suggest)
        .OnChanged([query](const TextEditingValue& next) { query = next; })
        .OnSelected([query](std::size_t, const TextEditingValue& next) { query = next; }),
  }.With(Spacing(16.0F), stretch);
  auto indicators = Column {
    RangeSlider(start, end)
        .Step(0.05F)
        .OnChanged([start, end](float low, float high) {
          start = low;
          end = high;
        }),
    Row {
      ProgressCircle(end),
      ProgressBar(end).With(Grow()),
      ProgressCircle(),
    }.With(Spacing(16.0F), CrossAlign(CrossAxisAlignment::Center)),
    ink::BrushSlider(start).With(Enabled(false)),
  }.With(Spacing(12.0F), stretch);
  return Column {
    Pair(
        wide,
        Section(labels::amount, family, std::move(editors)),
        Section(labels::range, family, std::move(indicators))
    ),
    Divider(),
    Pair(
        wide,
        Section(labels::date, family, Row {
          DatePicker(date).OnChanged([date](std::chrono::year_month_day next) { date = next; }),
        }),
        Section(labels::time, family, Row {
          TimePicker(time)
              .Step(std::chrono::minutes{5})
              .OnChanged([time](std::chrono::minutes next) { time = next; }),
        })
    ),
  }.With(Spacing(24.0F), stretch);
}

[[huxerui::composable]]
View Gallery(State<bool> dark) {
  const auto& theme = UseTheme();
  const bool wide = UseViewportClass() == ViewportClass::Expanded;
  const auto center = CrossAlign(CrossAxisAlignment::Center);
  const auto stretch = CrossAlign(CrossAxisAlignment::Stretch);
  const auto sample = UseString(labels::sample);
  auto saved = UseState(sample);
  auto draft = UseState(TextEditingValue::FromText(sample));
  auto search = UseState(TextEditingValue{});
  auto autosave = UseState(true);
  auto guides = UseState(false);
  auto spread = UseState(false);
  auto sync = UseState(true);
  auto alerts = UseState(false);
  auto value = UseState(0.65F);
  auto tab = UseState<std::size_t>(0);
  auto ink_tag = UseState(true);
  auto paper_tag = UseState(false);
  auto seal_tag = UseState(false);
  auto page = UseState<std::size_t>(0);
  auto face = UseState<std::size_t>(0);
  const auto family = face == 0 ? FontFamily::Named("serif") :
                      face == 1 ? FontFamily::System() : FontFamily::Monospace();
  const std::vector<std::string> choices{
      UseString(labels::serif), UseString(labels::sans), UseString(labels::mono),
  };
  auto pages = SegmentedButton({labels::basics, labels::more, labels::layers}, page)
      .OnChanged([page](std::size_t index) { page = index; });
  auto header = Row {
    Row {
      Image(app::images::circle).Tint(theme.colors.primary).With(Frame{.width = 42.0F, .height = 42.0F}),
      Text(labels::brand).Style({Font::FromFamily(family, 30.0F), theme.colors.primary}),
      Canvas([seal = theme.colors.secondary](PaintContext& paint, Size size) {
        paint.DrawRect({0, 0, size.width, size.height}, seal, 1.5F);
      }).With(Frame{.width = 10.0F, .height = 14.0F}),
    }.With(Spacing(8.0F), center),
    Spacer().With(Grow()),
    wide ? View(pages) : View(Spacer()),
    Spacer().With(Grow()),
    Row {
      Chip(labels::light, !dark).OnChanged([dark](bool) { dark = false; }),
      Chip(labels::dark, dark).OnChanged([dark](bool) { dark = true; }),
    }.With(Spacing(8.0F)),
  }.With(Spacing(12.0F), center);

  const auto toast = UseToast();
  const auto snack = UseSnackBar();
  const auto dialog = UseDialog();
  const auto sheet = UseBottomSheet();
  const auto popup = UsePopup();
  const auto menu = UseMenu();
  const auto popup_target = UseViewHandle();
  const auto menu_target = UseViewHandle();
  const auto save = [draft, saved, toast] {
    saved = draft->text;
    toast.Show(labels::saved);
  };
  const auto clear = [draft, snack] {
    const auto previous = draft->text;
    draft = TextEditingValue{};
    snack.Show(labels::cleared, labels::undo, [draft, previous] { draft = TextEditingValue::FromText(previous); });
  };
  const auto confirm = [dialog, clear] {
    dialog.Show(labels::confirm_title, labels::confirm_body, labels::clear, labels::cancel, clear);
  };
  auto actions = Flow {
    Button(labels::save).OnClick(save),
    Button(labels::cancel)
        .OnClick([draft, saved] { draft = TextEditingValue::FromText(saved); })
        .With(ink::Outlined{}),
    Button(labels::disabled).With(Enabled(false)),
    Button(labels::clear)
        .OnClick(confirm)
        .With(Background(Color::Transparent()), Foreground(theme.colors.error), theme.interactions.indication),
  }.With(Spacing(12.0F), center);
  const std::string& saved_title = saved;
  auto buttons = Column {
    std::move(actions),
    Row {
      IconButton(app::images::reset, labels::reset)
          .OnClick([draft, sample] { draft = TextEditingValue::FromText(sample); })
          .With(Tooltip(labels::reset)),
      Text(draft->text == saved_title ? labels::saved : labels::modified)
          .With(Foreground(theme.colors.on_surface_variant)),
    }.With(Spacing(12.0F), center),
  }.With(Spacing(14.0F), stretch);
  auto fields = Column {
    TextField(search)
        .LeadingIcon(app::images::search)
        .Placeholder(labels::search)
        .OnChanged([search](const TextEditingValue& next) { search = next; }),
    TextField(draft)
        .Placeholder(labels::title)
        .OnChanged([draft, saved, autosave](const TextEditingValue& next) {
          draft = next;
          if (autosave && !next.composition) {
            saved = next.text;
          }
        }),
  }.With(Spacing(14.0F), stretch);

  auto toggles = Column {
    Flow {
      ink::BrushCheckbox(labels::autosave, autosave).OnChanged([autosave](bool next) { autosave = next; }),
      ink::BrushCheckbox(labels::guides, guides).OnChanged([guides](bool next) { guides = next; }),
    }.With(Spacing(24.0F), center),
    Flow {
      ink::BrushRadioButton(labels::single, !spread).OnChanged([spread](bool next) { spread = !next; }),
      ink::BrushRadioButton(labels::double_page, spread).OnChanged([spread](bool next) { spread = next; }),
    }.With(Spacing(24.0F), center),
    Flow {
      ink::BrushSwitch(labels::sync, sync).OnChanged([sync](bool next) { sync = next; }),
      ink::BrushSwitch(labels::alerts, alerts).OnChanged([alerts](bool next) { alerts = next; }),
    }.With(Spacing(24.0F), center),
  }.With(Spacing(6.0F), stretch);
  const float fraction = value;
  auto progress = Column {
    Row {
      Text(labels::density),
      Spacer().With(Grow()),
      Text(std::to_string(std::lround(100 * fraction)) + "%"),
    }.With(center),
    ink::BrushSlider(value).OnChanged([value](float next) { value = next; }),
    ink::BrushProgress(fraction),
  }.With(Spacing(15.0F), stretch);

  auto navigation = Column {
    Tabs({labels::all_items, labels::favorites, labels::recent}, tab)
        .OnChanged([tab](std::size_t index) { tab = index; }),
    Flow {
      Chip(labels::tag_ink, ink_tag).OnChanged([ink_tag](bool next) { ink_tag = next; }),
      Chip(labels::tag_paper, paper_tag).OnChanged([paper_tag](bool next) { paper_tag = next; }),
      Chip(labels::tag_seal, seal_tag).OnChanged([seal_tag](bool next) { seal_tag = next; }),
    }.With(Spacing(12.0F), center),
  }.With(Spacing(16.0F), stretch);
  auto dropdown = Select(choices, face, [](const std::string& label) {
    return Text(label).Key(label);
  }).Label(labels::typeface)
    .OnChanged([face](std::size_t index) { face = index; });

  auto basics = Column {
    Pair(
        wide,
        Section(labels::buttons, family, std::move(buttons)),
        Section(labels::fields, family, std::move(fields))
    ),
    Divider(),
    Pair(
        wide,
        Section(labels::choice, family, std::move(toggles)),
        Section(labels::progress, family, std::move(progress))
    ),
    Divider(),
    Pair(
        wide,
        Section(labels::tabs, family, std::move(navigation)),
        Section(labels::dropdown, family, std::move(dropdown))
    ),
  }.With(Spacing(24.0F), stretch);

  const auto title = draft->text.empty() ? UseString(labels::empty) : draft->text;
  auto dialogs = Column {
    Text(labels::modal_copy),
    Flow {
      Button(labels::dialog).OnClick(confirm),
      Button(labels::sheet).OnClick([sheet, face] {
        sheet.Show([face](BottomSheetContext panel) {
          return Column {
            ink::Heading(labels::typeface),
            SegmentedButton({labels::serif, labels::sans, labels::mono}, face)
                .OnChanged([face](std::size_t index) { face = index; }),
            Button(labels::close).OnClick([panel] { panel.Dismiss(); }),
          }.With(Padding(24.0F), Spacing(18.0F), CrossAlign(CrossAxisAlignment::Stretch));
        });
      }).With(ink::Outlined{}),
    }.With(Spacing(14.0F)),
  }.With(Spacing(18.0F), stretch);
  auto anchors = Column {
    Text(labels::anchor_copy),
    Flow {
      Button(labels::popup).With(popup_target).OnClick([popup, popup_target, title] {
        popup.Show(popup_target, [title](PopupContext card) {
          return Column {
            ink::Heading(labels::current),
            Text(title),
            Button(labels::close).OnClick([card] { card.Dismiss(); }).With(ink::Outlined{}),
          }.With(Padding(22.0F), Spacing(14.0F), UseEnvironment<MenuStyle>().surface);
        });
      }),
      Button(labels::menu)
          .With(menu_target, ink::Outlined{})
          .OnClick([menu, menu_target, save, draft, sample, confirm] {
            menu.Show(menu_target, {
                MenuItem(labels::save, save),
                MenuItem(labels::reset, [draft, sample] { draft = TextEditingValue::FromText(sample); }),
                MenuSection{},
                MenuItem(labels::clear, confirm),
            });
          }),
    }.With(Spacing(14.0F)),
  }.With(Spacing(18.0F), stretch);
  auto notices = Column {
    Text(labels::notice_copy),
    Flow {
      Button(labels::toast).OnClick(save),
      Button(labels::snack).OnClick(clear).With(ink::Outlined{}),
    }.With(Spacing(14.0F)),
  }.With(Spacing(18.0F), stretch);
  auto layers = Column {
    Pair(
        wide,
        Section(labels::modal, family, std::move(dialogs)),
        Section(labels::anchored, family, std::move(anchors))
    ),
    Divider(),
    Pair(wide, Section(labels::notice, family, std::move(notices)), Section(labels::current, family, Text(title))),
  }.With(Spacing(28.0F), stretch);

  View content = page == 0 ? View(std::move(basics)) : page == 1 ? MoreControls(wide, family) : View(std::move(layers));
  return ScrollView {
    Column {
      std::move(header),
      wide ? View(Divider()) : View(std::move(pages)),
      std::move(content).Key(static_cast<std::size_t>(page)),
    }.With(Padding(EdgeInsets::Symmetric(wide ? 48.0F : 20.0F, 28.0F)), Spacing(24.0F), stretch),
  }.FillViewport().With(ScrollBar(), SafeAreaPadding{}, Background(theme.colors.background));
}

} // namespace

View App() {
  auto dark = UseState(UseSystemThemeBrightness() == ThemeBrightness::Dark);
  return ink::InkTheme(Gallery(dark), dark ? ThemeBrightness::Dark : ThemeBrightness::Light);
}

const Application application{
    App,
    {
        .window = {
            .title = "Ink Preview",
            .initial_size = {1140.0F, 780.0F},
        },
        .show_debug_overlay = false,
    }
};
