#ifdef INK_PREVIEW_MODULES
import Ink;
#else
#include <huxerui/huxerui.h>
#include <ink/ink.h>
#endif

#include <app_resources.h>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#include "landscape.h"

#include <chrono>
#include <cmath>
#include <coroutine>
#include <cstddef>
#include <iterator>
#include <memory>
#include <string_view>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif
#include <string>
#include <utility>
#include <vector>

using namespace huxerui;

#if defined(_WIN32)
void SetPreviewIcon(const WindowHandle& window);
#endif

namespace {

namespace labels = app::strings;

#if defined(_WIN32) || (defined(__APPLE__) && TARGET_OS_OSX) || \
    (defined(__linux__) && !defined(__ANDROID__) && !defined(__OHOS__) && !defined(__EMSCRIPTEN__))
using HeaderBar = WindowTitleBar;
constexpr auto chrome = WindowChromeMode::Custom;
#else
using HeaderBar = Row;
constexpr auto chrome = WindowChromeMode::System;
#endif
constexpr float title_bar_height = 60.0F;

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
View Materials(bool wide, FontFamily family) {
  const auto& theme = UseTheme();
  const auto& colors = theme.colors;
  const auto expanded = UseState(true);
  const auto selected = UseState<std::size_t>(1);
  const auto dropped = UseState(std::string{});
  const std::vector<std::string> names{
      UseString(labels::materials), UseString(labels::tag_ink), UseString(labels::tag_paper), UseString(labels::tag_seal),
  };
  auto style = UseEnvironment<TreeViewStyle>();
  style.selected_background = Color::Transparent();
  auto tree = TreeView<std::size_t>({0}, [names, selected, pigment = colors.on_surface, seal = colors.secondary](std::size_t i) {
    static const ImageResource icons[]{ink::icons::folder, ink::icons::brush, ink::icons::bookmark, ink::icons::seal};
    const bool current = i == selected;
    return Row {
      Image(icons[i]).Tint(current ? seal : pigment).With(Frame{.width = 19, .height = 19}),
      Text(names[i]).With(Grow()),
      current ? View(Image(ink::icons::check).Tint(seal).With(Frame{.width = 18, .height = 18})) : View{},
    }.With(Frame{.height = 32}, Padding(EdgeInsets::Symmetric(10, 0)), Spacing(9),
           CrossAlign(CrossAxisAlignment::Center), ink::BrushTreeItem{current}).Key(i);
  }, [names, expanded, selected](std::size_t i) {
    return TreeItemInfo{.label = names[i], .expandable = i == 0, .expanded = i == 0 && expanded,
                        .selected = i == selected};
  }).Children([](std::size_t) { return std::vector<std::size_t>{1, 2, 3}; })
      .Style(style)
      .Disclosure([seal = colors.secondary, motion = style.disclosure_motion](bool open) {
        return Image(ink::icons::back).Tint(seal)
            .With(Frame{.width = 16, .height = 16}, Rotation{AnimateTo(open ? 270.0F : 180.0F, motion)});
      })
      .ExpandOnSingleClick()
      .OnExpandedChanged([expanded](std::size_t, bool open) { expanded = open; })
      .OnSelectionChanged([selected](std::size_t i, bool on) { if (on) selected = i; })
      .Label(labels::materials)
      .With(Frame{.height = 144.0F}, ScrollBar(), ScrollPhysics{.overscroll = OverscrollMode::Disabled});
  const auto& name = names[selected];
  auto path = selected == 0 ? Breadcrumb({names.front()}) : Breadcrumb({names.front(), name});
  const AttributedText stamp{TextSpan(name).Style(ink::SealStyle(theme))};
  auto transfer = Column {
    std::move(path).OnSelected([expanded, selected](std::size_t) {
      expanded = true;
      selected = 0;
    }),
    Row {
      Text(stamp).LineHeight(LineHeight::Multiple(1.6F))
          .With(Padding(8.0F), DragSource::FromContent(TransferItem::FromAttributedText(stamp))),
      Text(labels::drag_hint).With(Foreground(colors.on_surface_variant), Grow()),
    }.With(Spacing(8.0F), CrossAlign(CrossAxisAlignment::Center)),
    Text(dropped->empty() ? UseString(labels::drop_hint) : dropped.Get())
        .LineLimit(2).Overflow(TextOverflow::Ellipsis)
        .With(Padding(12.0F), Background(colors.surface), Border::Bottom(colors.outline),
              DropTarget::Accepts<TransferItem>(),
              ContentDropTarget::Accepts({.formats = {.text = true}, .allows_multiple = false}))
        .On<DropEvents<TransferItem>::Dropped>([dropped](const TransferItem& item, const DropEvent&) {
          if (item.text) dropped = *item.text;
        })
        .On<ContentDropEvents::Dropped>([dropped](const auto& items, const ExternalDropEvent&) {
          if (!items.empty() && items.front().text) dropped = *items.front().text;
        }),
  }.With(Spacing(10.0F), CrossAlign(CrossAxisAlignment::Stretch));
  return Pair(wide, Section(labels::materials, family, std::move(tree)),
              Section(labels::transfer, family, std::move(transfer)));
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
    ink::BrushRangeSlider(start, end)
        .Step(0.05F)
        .OnChanged([start, end](float low, float high) {
          start = low;
          end = high;
        }),
    Row {
      ProgressCircle(end),
      ink::BrushProgress(end).With(Grow()),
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
    Materials(wide, family),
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

struct Appearance {
  State<bool> dark;
  State<std::size_t> pigment;
  State<bool> reduced;
};

struct Inscription {
  State<TextEditingValue> draft;
  State<std::string> saved;
  State<bool> autosave;

  void Edit(const TextEditingValue& next) const {
    draft = next;
    if (autosave && !next.composition) saved = next.text;
  }
};

Color Pigment(std::size_t index, const ThemeSpec& theme) {
  const bool dark = theme.brightness == ThemeBrightness::Dark;
  if (index == 1) return dark ? Color::Rgb(158, 201, 238) : Color::Rgb(36, 74, 112);
  if (index == 2) return dark ? Color::Rgb(150, 212, 181) : Color::Rgb(34, 92, 75);
  return theme.colors.on_surface;
}

[[huxerui::composable]]
View Studio(bool wide, Appearance appearance, FontFamily family, Inscription inscription,
            State<float> density, State<bool> seal, State<std::size_t> page) {
  const auto& theme = UseTheme();
  const auto& colors = theme.colors;
  const auto center = CrossAlign(CrossAxisAlignment::Center);
  const auto stretch = CrossAlign(CrossAxisAlignment::Stretch);
  const auto sample = UseString(labels::sample);
  const auto draft = inscription.draft;
  const auto title = draft->text.empty() ? UseString(labels::empty) : draft->text;
  const std::vector<std::string> names{
      UseString(labels::carbon), UseString(labels::indigo), UseString(labels::pine),
  };
  const auto percent = std::to_string(std::lround(100 * density.Get())) + "%";
  auto painting = Stack {
    preview::Landscape(theme, density, wide),
    Column {
      Row {
        Text(title).Style({Font::FromFamily(family, wide ? 40.0F : 26.0F), colors.primary})
            .LineLimit(1).Overflow(TextOverflow::Ellipsis)
            .With(Frame{.max_width = wide ? 360.0F : 212.0F}),
        seal ? View(Text(AttributedText{TextSpan(UseString(labels::brand)).Style(ink::SealStyle(theme))})
                        .With(Padding(5.0F))) : View{},
      }.With(Spacing(12.0F), center),
      Text(names[appearance.pigment] + "   ·   " + percent)
          .With(Foreground(colors.on_surface_variant), ink::BrushUnderline{}),
    }.With(Padding(EdgeInsets::Symmetric(wide ? 42.0F : 20.0F, wide ? 50.0F : 20.0F)), Spacing(12.0F)),
  }.With(Align{HorizontalAlignment::Stretch, VerticalAlignment::Stretch},
         Frame{.height = wide ? 270.0F : 236.0F}, UseEnvironment<MenuStyle>().surface, ClipChildren());

  std::vector<View> swatches;
  for (std::size_t i = 0; i < names.size(); ++i) {
    const auto color = Pigment(i, theme);
    swatches.push_back(Chip(names[i], i == appearance.pigment)
        .OnChanged([appearance, i](bool) { appearance.pigment = i; })
        .With(Foreground(i == appearance.pigment ? colors.on_primary : color)));
  }
  auto inks = Column {
    Flow(std::move(swatches)).With(Spacing(12.0F)),
    Row {Text(labels::density), Spacer().With(Grow()), Text(percent)}.With(center),
    ink::BrushSlider(density).OnChanged([density](float next) { density = next; }),
    ink::BrushProgress(density),
  }.With(Spacing(14.0F), stretch);
  auto editor = Column {
    TextField(draft).Placeholder(labels::title)
        .OnChanged([inscription](const TextEditingValue& next) { inscription.Edit(next); }),
    Flow {
      ink::BrushCheckbox(labels::show_seal, seal).OnChanged([seal](bool on) { seal = on; }),
      ink::BrushSwitch(labels::reduce_motion, appearance.reduced)
          .OnChanged([appearance](bool on) { appearance.reduced = on; }),
    }.With(Spacing(24.0F), center),
    Flow {
      Button(labels::open_controls).OnClick([page] { page = 1; }),
      Button(labels::reset_studio).With(ink::Outlined{}).OnClick([=] {
        appearance.pigment = 0;
        appearance.reduced = false;
        density = 0.65F;
        seal = true;
        inscription.Edit(TextEditingValue::FromText(sample));
      }),
    }.With(Spacing(14.0F)),
  }.With(Spacing(16.0F), stretch);
  return Column {
    std::move(painting),
    Pair(wide, Section(labels::pigment, family, std::move(inks)),
         Section(labels::inscription, family, std::move(editor))),
  }.With(Spacing(36.0F), stretch);
}

Task<void> ReportIconCopy(Task<bool> written, ToastHandle toast, std::string symbol) {
  if (co_await std::move(written)) toast.Show(symbol);
  else toast.Show(labels::copy_failed);
}

// Keep each sample a single focusable button, including the two caption lines.
struct IconCaption {
  class Extension;
  static constexpr float label_height = 22;
  static constexpr float code_height = 19;
  std::string label;
  std::string symbol;
  TextStyle title;
  TextStyle code;

  bool operator==(const IconCaption&) const = default;
};

class IconCaption::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const IconCaption& caption) : caption_(caption) {}

  void Update(ViewNode&, const IconCaption& caption) {
    if (caption_ == caption) return;
    caption_ = caption;
    InvalidatePaint(PaintInvalidation::Content);
  }

  void PaintAboveContent(const ViewNode& node, PaintContext& paint) const override {
    const auto bounds = node.ContentBounds();
    const float top = bounds.y + bounds.height;
    const TextLayoutOptions center{.align = TextAlign::Center, .vertical_align = TextVerticalAlign::Center,
                                   .wrap = TextWrap::NoWrap};
    paint.DrawText({bounds.x, top, bounds.width, label_height}, caption_.label, caption_.title, center);
    if (!caption_.symbol.empty()) {
      paint.DrawText({bounds.x, top + label_height, bounds.width, code_height}, caption_.symbol, caption_.code, center);
    }
  }

private:
  IconCaption caption_;
};

struct IconEntry {
  const ImageResource& image;
  StringResource label;
  std::size_t category;
  const char* name;
  const char* svg;
};

#if defined(__EMSCRIPTEN__)
// Keep the download inside the click gesture, including browsers without showSaveFilePicker.
EM_JS(void, DownloadIcon, (const char* name, const char* svg), {
  const url = URL.createObjectURL(new Blob([UTF8ToString(svg)], {type: 'image/svg+xml'}));
  const link = document.createElement('a');
  link.href = url;
  link.download = UTF8ToString(name) + '.svg';
  link.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
});
#else
Task<void> SaveIcon(std::shared_ptr<FilePicker> picker, File directory, IconEntry entry, ToastHandle toast) {
  const auto filename = std::string(entry.name) + ".svg";
  const auto local = directory.Child("ink-preview-" + filename);
  if (!picker || !picker->CanSaveFiles() || !(co_await local.WriteStringAsync(entry.svg))) {
    toast.Show(labels::icon_export_failed);
    co_return;
  }
  SaveFileOptions options{.suggested_name = filename,
                          .filter = {.name = "SVG", .extensions = {"svg"}, .content_types = {"image/svg+xml"}}};
  const auto result = co_await picker->SaveFileAsync(local, options);
  co_await local.DeleteAsync();
  if (result.saved) toast.Show(labels::icon_exported);
}
#endif

[[huxerui::composable]]
View IconGallery(bool wide, FontFamily family) {
#include "icon_catalog.inc"
  const auto& theme = UseTheme();
  const auto& colors = theme.colors;
  const auto center = CrossAlign(CrossAxisAlignment::Center);
  const auto stretch = CrossAlign(CrossAxisAlignment::Stretch);
  const auto window = UseWindow().ClientSize();
  const bool compact = !wide || window.width < 960;
  const bool short_window = window.height < 490;
  const auto query = UseState(TextEditingValue{});
  const auto group = UseState<std::size_t>(0);
  const auto size = UseState<std::size_t>(3);
  const auto red = UseState(false);
  const auto details = UseState(false);
  const auto application = UseApplication();
  const auto clipboard = application.Clipboard();
  const auto tasks = UseTaskScope();
  const auto toast = UseToast();
  const auto dialog = UseDialog();
  const auto copy = [=](std::string value, std::string message) {
    if (!clipboard) {
      toast.Show(labels::copy_failed);
      return;
    }
    tasks.Launch(ReportIconCopy(clipboard->WriteItemAsync({.text = std::move(value)}), toast, message));
  };
#if defined(__EMSCRIPTEN__)
  const auto save = [](IconEntry entry) { DownloadIcon(entry.name, entry.svg); };
#else
  const auto picker = UseService<FilePicker>();
  const auto save = [=](IconEntry entry) {
    tasks.Launch(SaveIcon(picker, application.Directories().cache_directory, entry, toast));
  };
#endif
  const auto lowercase = [](std::string text) {
    for (char& c : text) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return text;
  };
  const auto term = lowercase(query->text);
  const bool qualified = term.find(':') != std::string::npos;
  struct Match {
    const IconEntry* entry;
    std::string label;
  };
  std::vector<Match> matches;
  matches.reserve(std::size(catalog));
  std::size_t counts[std::size(categories)]{};
  for (const auto& entry : catalog) {
    const auto label = UseString(entry.label);
    if (qualified) {
      if ((std::string("ink::icons::") + entry.name).find(term) == std::string::npos) continue;
    } else if (!term.empty() && std::string_view(entry.name).find(term) == std::string::npos &&
               lowercase(label).find(term) == std::string::npos) {
      continue;
    }
    ++counts[0];
    ++counts[entry.category];
    if (group == 0 || group == entry.category) matches.push_back({&entry, label});
  }
  std::vector<std::string> groups;
  groups.reserve(std::size(categories));
  for (std::size_t i = 0; i < std::size(categories); ++i) {
    groups.push_back(UseString(categories[i]) + "  " + std::to_string(counts[i]));
  }
  auto search = TextField(query).LeadingIcon(ink::icons::search)
      .Placeholder(labels::icon_search_hint)
      .OnChanged([query](const TextEditingValue& next) { query = next; });
  if (!query->text.empty()) {
    search = std::move(search).TrailingIcon(ink::icons::close, labels::icon_clear)
        .OnTrailingIconClick([query] { query = TextEditingValue{}; });
  }
  const auto option = [](const std::string& label) { return Text(label).Key(label); };
  auto category = Select(groups, group, option).Label(labels::icon_group)
      .OnChanged([group](std::size_t next) { group = next; });
  constexpr float sizes[] = {16, 20, 24, 32, 48, 64};
  const auto resize = [size](std::size_t next) { size = next; };
  auto dimensions = compact
      ? View(Select(std::vector<std::string>{"16 px","20 px","24 px","32 px","48 px","64 px"}, size, option)
          .Label(labels::icon_size).OnChanged(resize).With(Frame{.width = 95}))
      : View(SegmentedButton({"16", "20", "24", "32", "48", "64"}, size).OnChanged(resize));
  auto tint = Chip(labels::icon_cinnabar, red).OnChanged([red](bool next) { red = next; })
      .With(Foreground(red ? colors.on_primary : colors.secondary));
  auto mode = Chip(labels::icon_details, details).OnChanged([details](bool next) { details = next; });
  auto controls = compact
      ? View(Column {
          Row{std::move(category).With(Frame{.width = 135}), std::move(search).With(Grow())}.With(Spacing(8), center),
          Row{std::move(dimensions), Spacer().With(Grow()), std::move(tint), std::move(mode)}.With(Spacing(6), center),
        }.With(Spacing(6), stretch))
      : View(Column {
          Row {
            Column{ink::Heading(labels::icon_title, family),
                   Text(labels::icon_hint).With(Foreground(colors.on_surface_variant))}.With(Grow(), Spacing(5)),
            std::move(search).With(Frame{.width = 300}),
          }.With(center),
          Row{std::move(category).With(Frame{.width = 185}), Spacer().With(Grow()), std::move(dimensions),
              Text("px"), Spacer().With(Grow()), std::move(tint), std::move(mode)}.With(Spacing(10), center),
        }.With(Spacing(short_window ? 6 : 16), stretch));

  auto style = UseEnvironment<IconButtonStyle>();
  const auto pigment = red ? colors.secondary : colors.primary;
  style.normal = {.foreground = pigment};
  style.icon_size = sizes[size];
  style.minimum_interactive_size = 64;
  auto feedback = theme.interactions.indication;
  if (feedback.hover) {
    feedback.hover->enter = SnapSpec{};
    feedback.hover->exit = SnapSpec{};
  }
  const auto& type = theme.typography;
  const TextStyle title{Font::FromFamily(type.family, type.body_medium), colors.on_surface};
  const TextStyle code{Font::FromFamily(FontFamily::Monospace(), 12.0F), colors.on_surface_variant};
  const float caption = IconCaption::label_height + (wide ? IconCaption::code_height : 0);
  const float height = style.minimum_interactive_size + caption + 20;
  const auto copied = UseString(labels::icon_copied);
  const bool inspect = details;
  const auto surface = UseEnvironment<DialogStyle>().surface;
  const float preview_size = short_window ? 64.0F : 104.0F;
  const auto tile = [=](const Match& item) {
    const auto& entry = *item.entry;
    const auto symbol = std::string("ink::icons::") + entry.name;
    auto button = IconButton(entry.image, item.label).OnClick([=] {
      if (!inspect) {
        copy(symbol, symbol);
        return;
      }
      dialog.Show([=](DialogContext panel) {
        return Column {
          Row{Text(item.label).With(Grow()), IconButton(ink::icons::close, labels::close)
              .OnClick([panel] { panel.Dismiss(); })}.With(center),
          Image(entry.image).Tint(pigment).With(Frame{.width = preview_size, .height = preview_size}),
          Text(symbol).Style(code),
          Flow{
            Button(labels::icon_name).OnClick([=] { copy(symbol, symbol); }),
            Button(labels::icon_source).OnClick([=] { copy(entry.svg, copied); }).With(ink::Outlined{}),
            Button(labels::icon_export).OnClick([=] { save(entry); }).With(ink::Outlined{}),
          }.With(Spacing(8)),
        }.With(Frame{.width = 446}, Padding(18), Spacing(short_window ? 6 : 12), center, surface);
      });
    });
    return std::move(button)
        .With(Padding(EdgeInsets{10, 0, 10 + caption, 0}), feedback,
              IconCaption{item.label, wide ? symbol : "", title, code}).Key(entry.name);
  };
  auto paper = UseEnvironment<MenuStyle>().surface;
  paper.shadow.reset();
  // Recreate the viewport only when filtering. Resize, tint and inspect keep the scroll position.
  View grid = matches.empty() ? View(Text(labels::no_icons).With(Padding(20)))
      : View(VirtualGrid(std::move(matches), tile)
          .Columns(GridColumns::Adaptive(wide ? 173.0F : 105.0F))
          .RowExtent(height).CacheExtent(0)
          .With(paper, ScrollBar()).Key(std::to_string(group.Get()) + ":" + term));
  return Column {
    std::move(controls),
    ProvideEnvironment(style, std::move(grid).With(Grow())),
  }.With(Spacing(short_window ? 6 : 16), stretch, Grow(),
         Padding(EdgeInsets::Symmetric(wide ? 48.0F : 16.0F, short_window ? 6.0F : 18.0F)));
}

[[huxerui::composable]]
View GalleryHeader(bool wide, FontFamily family, State<std::size_t> page, State<bool> dark) {
  const auto& colors = UseTheme().colors;
  const auto center = CrossAlign(CrossAxisAlignment::Center);
  const float width = UseWindow().ClientSize().width;
  // Allow for caption controls and leave space to drag on either side of the navigation.
  const bool desktop = chrome == WindowChromeMode::Custom;
  const bool stacked = !wide || (desktop && width < 960.0F);
  const bool compact = width < (desktop ? 540.0F : 380.0F);
  auto segment = UseEnvironment<SegmentedButtonStyle>();
  segment.padding = EdgeInsets::Symmetric(wide ? 10.0F : 4.0F, 7.0F);
  auto pages = ProvideEnvironment(segment,
      SegmentedButton({labels::studio, wide ? labels::basics : labels::short_basics,
                       wide ? labels::more : labels::short_more, wide ? labels::layers : labels::short_layers,
                       labels::icons}, page)
          .OnChanged([page](std::size_t index) { page = index; }));

  View palette;
  if (compact) {
    const auto next = dark ? labels::light : labels::dark;
    palette = IconButton(dark ? ink::icons::sun : ink::icons::moon, next)
        .With(Tooltip(next)).OnClick([dark] { dark = !dark; });
  } else {
    palette = Row {
      Chip(ink::icons::sun, labels::light, !dark).OnChanged([dark](bool) { dark = false; }),
      Chip(ink::icons::moon, labels::dark, dark).OnChanged([dark](bool) { dark = true; }),
    }.With(Spacing(6.0F));
  }
  auto bar = HeaderBar {
    Row {
      Image(app::images::circle).Tint(colors.primary).With(Frame{.width = 32.0F, .height = 32.0F}),
      Text(labels::brand).Style({Font::FromFamily(family, 22.0F), colors.primary}),
      Canvas([seal = colors.secondary](PaintContext& paint, Size size) {
        paint.DrawRect({0, 0, size.width, size.height}, seal, 1.5F);
      }).With(Frame{.width = 8.0F, .height = 12.0F}),
    }.With(Spacing(6.0F), center),
    Spacer().With(Grow()),
    stacked ? View{} : std::move(pages),
    stacked ? View{} : Spacer().With(Grow()),
    std::move(palette),
  }.With(Frame{.height = title_bar_height}, Padding(EdgeInsets::Symmetric(compact ? 12.0F : 20.0F, 0)),
         center, Background(colors.background));
  return Column {
    std::move(bar),
    stacked ? Column{std::move(pages)}.With(CrossAlign(CrossAxisAlignment::Stretch),
                                           Padding(EdgeInsets::Symmetric(12.0F, 6.0F))) : View{},
    Divider(),
  }.With(CrossAlign(CrossAxisAlignment::Stretch));
}

[[huxerui::composable]]
View Gallery(Appearance appearance) {
  const auto seal = UseState(true);
  const auto& theme = UseTheme();
  const bool wide = UseViewportClass() == ViewportClass::Expanded;
  const auto center = CrossAlign(CrossAxisAlignment::Center);
  const auto stretch = CrossAlign(CrossAxisAlignment::Stretch);
  const auto sample = UseString(labels::sample);
  auto saved = UseState(sample);
  auto draft = UseState(TextEditingValue::FromText(sample));
  auto search = UseState(TextEditingValue{});
  auto autosave = UseState(true);
  const Inscription inscription{draft, saved, autosave};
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
  const auto toast = UseToast();
  const auto snack = UseSnackBar();
  const auto dialog = UseDialog();
  const auto sheet = UseBottomSheet();
  const auto popup = UsePopup();
  const auto menu = UseMenu();
  const auto popup_target = UseViewHandle();
  const auto menu_target = UseViewHandle();
  const auto show = [&](View content) -> View {
    // The virtual grid needs bounded height and owns its scroll gestures.
    return Column {
      GalleryHeader(wide, family, page, appearance.dark),
      page == 4 ? std::move(content) : View(ScrollView {
        Column{std::move(content)}.With(Padding(EdgeInsets::Symmetric(wide ? 48.0F : 20.0F, 24.0F)), stretch),
      }.FillViewport().With(Grow(), ScrollBar()).Key(static_cast<std::size_t>(page))),
    }.With(stretch, SafeAreaPadding{}, Background(theme.colors.background));
  };
  if (page == 0) return show(Studio(wide, appearance, family, inscription, value, seal, page));
  if (page == 2) return show(MoreControls(wide, family));
  if (page == 4) return show(IconGallery(wide, family));
  const auto save = [draft, saved, toast] {
    saved = draft->text;
    toast.Show(labels::saved);
  };
  const auto reset = [inscription, sample] { inscription.Edit(TextEditingValue::FromText(sample)); };
  const auto clear = [inscription, draft, snack] {
    const auto previous = draft->text;
    inscription.Edit(TextEditingValue{});
    snack.Show(labels::cleared, labels::undo, [inscription, previous] {
      inscription.Edit(TextEditingValue::FromText(previous));
    });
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
      IconButton(ink::icons::reset, labels::reset)
          .OnClick(reset)
          .With(Tooltip(labels::reset)),
      Text(draft->text == saved_title ? labels::saved : labels::modified)
          .With(Foreground(theme.colors.on_surface_variant)),
    }.With(Spacing(12.0F), center),
  }.With(Spacing(14.0F), stretch);
  auto fields = Column {
    TextField(search)
        .LeadingIcon(ink::icons::search)
        .Placeholder(labels::search)
        .OnChanged([search](const TextEditingValue& next) { search = next; }),
    TextField(draft)
        .Placeholder(labels::title)
        .OnChanged([inscription](const TextEditingValue& next) { inscription.Edit(next); }),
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

  if (page == 1) return show(std::move(basics));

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
          .OnClick([menu, menu_target, save, reset, confirm, autosave] {
            menu.Show(menu_target, {
                MenuItem(labels::save, save),
                MenuItem(ink::icons::reset, labels::reset, reset),
                MenuItem(labels::autosave, [autosave] { autosave = !autosave; }).Checked(autosave),
                MenuSection{},
                MenuItem(labels::clear, confirm),
            }, {.max_height = 148.0F});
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
    Pair(wide, Section(labels::notice, family, std::move(notices)),
         Section(labels::current, family, Text(title).LineHeight(LineHeight::Multiple(1.6F)).With(ink::BrushUnderline{}))),
  }.With(Spacing(28.0F), stretch);

  return show(std::move(layers));
}

} // namespace

View App() {
#if defined(_WIN32)
  Lifecycle([window = UseWindow()] { SetPreviewIcon(window); });
#endif
  const bool systemDark = UseSystemThemeBrightness() == ThemeBrightness::Dark;
  const Appearance appearance{UseState(systemDark), UseState<std::size_t>(0), UseState(false)};
#if defined(__EMSCRIPTEN__)
  Lifecycle([dark = appearance.dark, systemDark] { dark = systemDark; }, systemDark);
#endif
  auto tokens = ink::InkThemeSpec(appearance.dark ? ThemeBrightness::Dark : ThemeBrightness::Light);
  tokens.colors.primary = Pigment(appearance.pigment, tokens);
  tokens.motion.reduced_motion = appearance.reduced;
  return Theme{ink::InkThemeDefinition(tokens), Gallery(appearance)};
}

const Application application{
    App,
    {
        .window = {
            .title = "Ink Preview",
            .initial_size = {1140.0F, 780.0F},
            .minimum_size = Size{360.0F, 320.0F},
            .chrome_mode = chrome,
            .title_bar_height = title_bar_height,
        },
        .show_debug_overlay = false,
    }
};
