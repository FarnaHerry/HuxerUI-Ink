#include <ink/ink.h>

#include <algorithm>
#include <utility>

#include <huxerui/layout.h>
#include <huxerui/paint.h>

#include "brush.h"

namespace ink {
namespace {

using namespace huxerui;
using ink::detail::Mark;
using ink::detail::Pigment;

struct Indicator {
  class Extension;
  Bitmap texture;
  Size size;
  float opacity;
  bool centered;

  bool operator==(const Indicator&) const = default;
};

class Indicator::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const Indicator& value) : value_(value) {}

  void Update(ViewNode&, const Indicator& value) {
    if (value != value_) {
      value_ = value;
      InvalidatePaint(PaintInvalidation::Content);
    }
  }

  void PaintBehindContent(const ViewNode& node, PaintContext& paint) const override {
    const auto area = node.ContentBounds();
    if (area.IsEmpty()) {
      return;
    }
    const float width = std::min(area.width, value_.size.width);
    const float height = std::min(area.height, value_.size.height);
    const float x = area.x + (value_.centered ? (area.width - width) / 2 : -1.5F);
    const float y = area.y + (area.height - height) / 2;
    const float opacity = node.IsEnabled() ? value_.opacity : value_.opacity * 0.32F;
    paint.DrawImage(value_.texture, {x, y, width, height}, ImageSampling::Linear, opacity);
  }

private:
  Indicator value_;
};

struct ToggleInk {
  Mark mark;
  bool selected;
  bool centered;

  void Configure(ModifierContext& context) const {
    const auto& colors = context.GetEnvironment<ThemeSpec>().colors;
    const auto pigment = selected ? colors.primary : colors.on_surface;
    Size size;
    if (mark == Mark::Track) {
      const auto& style = context.GetEnvironment<SwitchStyle>();
      size = {style.width + 3.0F, style.height + 5.0F};
    } else {
      const float side = mark == Mark::Ring ? context.GetEnvironment<RadioButtonStyle>().size
                                            : context.GetEnvironment<CheckboxStyle>().size;
      size = {side + 3.0F, side + 3.0F};
    }
    const float opacity = selected ? 1.0F : mark == Mark::Track ? 0.20F : 0.64F;
    context.Apply(Indicator{Pigment(mark, pigment), size, opacity, centered});
  }

  bool operator==(const ToggleInk&) const = default;
};

struct SliderInk {
  class Extension;
  Bitmap line;
  Bitmap dot;
  float inset;
  float fraction;

  bool operator==(const SliderInk&) const = default;
};

class SliderInk::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const SliderInk& value) : value_(value) {}

  void Update(ViewNode&, const SliderInk& value) {
    if (value != value_) {
      value_ = value;
      InvalidatePaint(PaintInvalidation::Content);
    }
  }

  void PaintBehindContent(const ViewNode& node, PaintContext& paint) const override {
    const Rect area = node.Bounds();
    if (area.IsEmpty()) {
      return;
    }
    const float alpha = node.IsEnabled() ? 1.0F : 0.32F;
    const float inset = std::min(value_.inset, area.width / 2);
    const float width = area.width - 2 * inset;
    const float mid = area.y + area.height / 2;
    const float height = std::min(area.height, 7.0F);
    Rect track{area.x + inset, mid - height / 2, width, height};
    if (width > 0) {
      paint.DrawImage(value_.line, track, ImageSampling::Linear, alpha * 0.26F);
      track.width *= value_.fraction;
      if (track.width > 0) {
        paint.DrawImage(value_.line, track, ImageSampling::Linear, alpha);
      }
    }
    const float radius = std::min(inset, area.height / 2);
    if (radius > 0) {
      const float x = track.x + track.width;
      paint.DrawImage(value_.dot, {x - radius, mid - radius, radius * 2, radius * 2}, ImageSampling::Linear, alpha);
    }
  }

private:
  SliderInk value_;
};

struct SliderWash {
  float fraction;

  void Configure(ModifierContext& context) const {
    const auto& style = context.GetEnvironment<SliderStyle>();
    const auto& colors = context.GetEnvironment<ThemeSpec>().colors;
    // The native track reserves half the largest thumb width at each end, even at rest.
    const float inset = std::max({style.thumb_width, style.hovered_thumb_width, style.pressed_thumb_width}) / 2;
    context.Apply(SliderInk{Pigment(Mark::Line, colors.primary), Pigment(Mark::Drop, style.thumb), inset, fraction});
  }

  bool operator==(const SliderWash&) const = default;
};

} // namespace

huxerui::Checkbox BrushCheckbox(huxerui::StringVariant label, bool checked) {
  const bool centered = label == StringVariant("");
  return Checkbox(std::move(label), checked).With(ToggleInk{checked ? Mark::Check : Mark::Square, checked, centered});
}

huxerui::RadioButton BrushRadioButton(huxerui::StringVariant label, bool selected) {
  const bool centered = label == StringVariant("");
  return RadioButton(std::move(label), selected).With(ToggleInk{Mark::Ring, selected, centered});
}

huxerui::Switch BrushSwitch(huxerui::StringVariant label, bool checked) {
  const bool centered = label == StringVariant("");
  return Switch(std::move(label), checked).With(ToggleInk{Mark::Track, checked, centered});
}

huxerui::Slider BrushSlider(float value, float minimum, float maximum) {
  auto slider = Slider(value).Range(minimum, maximum);
  const float fraction = (std::clamp(value, minimum, maximum) - minimum) / (maximum - minimum);
  return std::move(slider).With(SliderWash{fraction});
}

} // namespace ink
