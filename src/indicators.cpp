#include <ink/ink.h>

#include <algorithm>
#include <utility>
#include <vector>

#include <huxerui/layout.h>
#include <huxerui/paint.h>

#include "brush.h"

namespace ink {
namespace {

using namespace huxerui;
using ink::detail::Mark;
using ink::detail::Pigment;

struct Underline {
  class Extension;
  Bitmap stroke;

  bool operator==(const Underline&) const = default;
};

class Underline::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const Underline& value) : stroke_(value.stroke) {}

  void Update(ViewNode&, const Underline& value) {
    if (stroke_ != value.stroke) {
      stroke_ = value.stroke;
      InvalidatePaint(PaintInvalidation::Content);
    }
  }

  PaintInvalidation PrepareGeometry(ViewNode& node, TextMeasurer&) override {
    std::vector<Rect> strokes;
    if (const auto paragraph = node.TextGeometry()) {
      for (const auto& line : paragraph->Lines()) {
        const auto& box = line.bounds;
        const float height = std::min(5.0F, box.height * 0.2F);
        const float y = std::min(line.baseline + 1.0F, box.y + box.height - height);
        const auto stroke = Rect{box.x, y, box.width, height}.Intersection(paragraph->ContentBounds());
        if (!stroke.IsEmpty()) strokes.push_back(stroke);
      }
    }
    if (strokes == strokes_) return PaintInvalidation::None;
    strokes_ = std::move(strokes);
    return PaintInvalidation::Content;
  }

  void PaintBehindContent(const ViewNode&, PaintContext& paint) const override {
    for (const auto& stroke : strokes_) paint.DrawImage(stroke_, stroke);
  }

private:
  Bitmap stroke_;
  std::vector<Rect> strokes_;
};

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
  std::optional<float> fraction;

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

  PaintInvalidation PrepareGeometry(ViewNode& node, TextMeasurer&) override {
    if (value_.fraction) return PaintInvalidation::None;
    // RangeSlider mounts a layout inside its scope. Use the final handle positions
    // so range changes, minimum separation and outer padding are all reflected.
    if (node.ChildCount() != 1 || node.ChildAt(0).ChildCount() != 2) {
      if (!range_) return PaintInvalidation::None;
      range_.reset();
      return PaintInvalidation::Content;
    }
    const auto& layout = node.ChildAt(0);
    const auto offset = layout.LayoutOffset();
    const auto center = [offset](const ViewNode& handle) {
      return offset.x + handle.LayoutOffset().x + handle.Bounds().width / 2;
    };
    const RangeGeometry range{
        {offset.x, offset.y, layout.Bounds().width, layout.Bounds().height},
        center(layout.ChildAt(0)), center(layout.ChildAt(1)),
    };
    if (range_ == range) return PaintInvalidation::None;
    range_ = range;
    return PaintInvalidation::Content;
  }

  void PaintBehindContent(const ViewNode& node, PaintContext& paint) const override {
    if (!value_.fraction && !range_) return;
    const Rect area = value_.fraction ? node.Bounds() : range_->bounds;
    if (area.IsEmpty()) {
      return;
    }
    const float alpha = node.IsEnabled() ? 1.0F : 0.32F;
    const float inset = std::min(value_.inset, area.width / 2);
    const float width = area.width - 2 * inset;
    const float mid = area.y + area.height / 2;
    const float height = std::min(area.height, 7.0F);
    const Rect track{area.x + inset, mid - height / 2, width, height};
    const float start = value_.fraction ? track.x : range_->start;
    const float end = value_.fraction ? track.x + width * *value_.fraction : range_->end;
    if (width > 0) {
      paint.DrawImage(value_.line, track, ImageSampling::Linear, alpha * 0.26F);
      if (end > start) {
        paint.DrawImage(value_.line, {start, track.y, end - start, height}, ImageSampling::Linear, alpha);
      }
    }
    const float radius = std::min(inset, area.height / 2);
    if (radius > 0) {
      const auto dot = [&](float x) {
        paint.DrawImage(value_.dot, {x - radius, mid - radius, radius * 2, radius * 2}, ImageSampling::Linear, alpha);
      };
      if (!value_.fraction && start != end) dot(start);
      dot(end);
    }
  }

private:
  struct RangeGeometry {
    Rect bounds;
    float start;
    float end;

    bool operator==(const RangeGeometry&) const = default;
  };

  SliderInk value_;
  std::optional<RangeGeometry> range_;
};

struct SliderWash {
  std::optional<float> fraction;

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

void BrushUnderline::Configure(huxerui::ModifierContext& context) const {
  context.Apply(Underline{Pigment(Mark::Line, context.GetEnvironment<ThemeSpec>().colors.secondary)});
}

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

huxerui::RangeSlider BrushRangeSlider(float start, float end) {
  return RangeSlider(start, end).With(SliderWash{});
}

} // namespace ink
