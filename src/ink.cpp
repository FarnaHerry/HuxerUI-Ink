#include <ink/ink.h>

#include <algorithm>
#include <cmath>
#include <utility>

#include <huxerui/layout.h>
#include <huxerui/navigation.h>
#include <huxerui/paint.h>
#include <huxerui/presentation.h>

#include "brush.h"

namespace ink {
namespace {

using namespace huxerui;
using ink::detail::Mark;
using ink::detail::Pigment;

Color Fade(Color color, float opacity) {
  color.alpha *= opacity;
  return color;
}

VisualFill MarkFill(Mark mark, Color color, float opacity = 1.0F) {
  return ImageFill{.source = Pigment(mark, color), .opacity = opacity};
}

AnimationSpec Timing(const MotionScheme& motion, AnimationSpec animation) {
  if (motion.reduced_motion) return SnapSpec{};
  return animation;
}

std::optional<PresentationMotion> Reveal(const MotionScheme& motion, float offset, float scale) {
  if (motion.reduced_motion) return std::nullopt;
  return PresentationMotion{
      .enter = PresentationEffect{TweenSpec{motion.normal, motion.enter}}
                   .Opacity(0.0F).Offset({0, offset}).Scale(scale),
      .exit = PresentationEffect{TweenSpec{motion.fast, motion.exit}}
                  .Opacity(0.0F).Offset({0, offset * 0.5F}).Scale(scale),
  };
}

std::optional<ScrimMotion> Scrim(const MotionScheme& motion) {
  if (motion.reduced_motion) return std::nullopt;
  return ScrimMotion{TweenSpec{motion.normal, motion.enter}, TweenSpec{motion.fast, motion.exit}};
}

Indication Feedback(const ThemeSpec& theme, Color pigment) {
  const auto& motion = theme.motion;
  const auto layer = [&](float opacity) {
    return IndicationLayer{
        .fill = MarkFill(Mark::Wash, pigment, opacity),
        .enter = Timing(motion, TweenSpec{motion.fast, motion.enter}),
        .exit = Timing(motion, TweenSpec{motion.normal, motion.exit}),
    };
  };
  return {.hover = layer(0.09F), .press = layer(0.18F)};
}

void SetControls(ThemeDefinition& definition, const ThemeSpec& theme) {
  const auto& c = theme.colors;
  const auto& type = theme.typography;
  const auto label = Font::FromFamily(type.family, type.label_large).WithWeight(type.label_weight);
  const auto muted = Fade(c.on_surface, theme.interactions.disabled_opacity);
  const auto wash = MarkFill(Mark::Wash, c.on_surface, 0.095F);
  const auto feedback = theme.interactions.indication;
  const SurfaceStyle disabled{.background = wash, .foreground = muted};
  definition.Set(ButtonStyle{
      .normal = {.background = MarkFill(Mark::Stroke, c.primary), .corner_radii = CornerRadii{}},
      .disabled = disabled,
      .label_style = TextStyle{label, c.on_primary},
      .padding = EdgeInsets::Symmetric(24.0F, 9.0F),
      .minimum_width = 84.0F,
      .minimum_height = 42.0F,
      .indication = Feedback(theme, c.on_primary),
  });
  definition.Set(IconButtonStyle{
      .normal = {.background = MarkFill(Mark::Square, c.on_surface), .foreground = c.on_surface},
      .disabled = disabled,
      .icon_size = 19.0F,
      .indication = feedback,
  });
  definition.Set(ChipStyle{
      .normal = {.background = wash, .foreground = c.on_surface},
      .selected = {.background = MarkFill(Mark::Wash, c.primary), .foreground = c.on_primary},
      .disabled = disabled,
      .label_style = TextStyle{label, c.on_surface},
      .padding = EdgeInsets::Symmetric(15.0F, 6.0F),
      .minimum_height = 32.0F,
      .indication = feedback,
      .selected_indication = Feedback(theme, c.on_primary),
  });
  definition.Set(SegmentedButtonStyle{
      .track_background = wash,
      .corner_radii = CornerRadii{theme.shapes.small},
      .track_padding = EdgeInsets::All(3.0F),
      .background = Color::Transparent(),
      .selected_background = MarkFill(Mark::Wash, c.primary),
      .label_style = TextStyle{label, c.on_surface},
      .selected_label = c.on_primary,
      .border = Border{Color::Transparent(), 0},
      .selected_border = Border{Color::Transparent(), 0},
      .indication = feedback,
      .selected_indication = Feedback(theme, c.on_primary),
      .selection_animation = Timing(theme.motion, theme.motion.responsive),
  });
  definition.Set(TabsStyle{
      .label_style = TextStyle{label, c.on_surface_variant},
      .selected_label = c.on_surface,
      .disabled_label = muted,
      .indicator = c.secondary,
      .indicator_sizing = TabIndicatorSizing::Content,
      .indicator_height = 3.0F,
      .divider_color = Fade(c.on_surface, 0.16F),
      .divider_height = 1.0F,
      .minimum_item_width = 70.0F,
      .minimum_height = 40.0F,
      .indication = feedback,
      .indicator_motion = Timing(theme.motion, theme.motion.responsive),
  });
  definition.Set(DividerStyle{Fade(c.on_surface, 0.16F), 1.0F});
}

SurfaceStyle Paper(const ThemeSpec& theme) {
  return {
      .background = MarkFill(Mark::Paper, theme.colors.surface),
      .foreground = theme.colors.on_surface,
      .corner_radii = CornerRadii{theme.shapes.small},
      .shadow = Shadow{theme.colors.scrim, {0, 5}, 18.0F, -3.0F},
  };
}

void SetLayers(ThemeDefinition& definition, const ThemeSpec& theme) {
  const auto& c = theme.colors;
  const auto& motion = theme.motion;
  const auto& type = theme.typography;
  const auto label = Font::FromFamily(type.family, type.label_large).WithWeight(type.label_weight);
  const auto body = Font::FromFamily(type.family, type.body_medium);
  const auto paper = Paper(theme);
  const SurfaceStyle notice{
      .background = MarkFill(Mark::Paper, c.inverse_surface),
      .foreground = c.inverse_on_surface,
      .corner_radii = CornerRadii{theme.shapes.small},
      .shadow = paper.shadow,
  };
  definition.Set(DialogStyle{
      .scrim = c.scrim,
      .surface = paper,
      .title_style = {Font::FromFamily(FontFamily::Named("serif"), type.title_large), c.on_surface},
      .message_style = {body, c.on_surface_variant},
      .positive_action_style = {label, c.on_primary},
      .negative_action_style = {label, c.on_surface},
      .positive_action_background = MarkFill(Mark::Stroke, c.primary),
      .negative_action_background = MarkFill(Mark::Outline, c.on_surface),
      .positive_action_indication = Feedback(theme, c.on_primary),
      .negative_action_indication = theme.interactions.indication,
      .content_padding = EdgeInsets::All(26.0F),
      .action_padding = EdgeInsets::Symmetric(22.0F, 9.0F),
      .content_spacing = 18.0F,
      .action_spacing = 12.0F,
      .action_corner_radii = CornerRadii{},
      .minimum_action_height = 40.0F,
      .minimum_width = 320.0F,
      .maximum_width = 440.0F,
      .motion = Reveal(motion, 8.0F, 0.98F),
      .scrim_motion = Scrim(motion),
  });
  definition.Set(BottomSheetStyle{
      .scrim = c.scrim,
      .surface = paper,
      .drag_handle = c.secondary,
      .drag_handle_size = {36.0F, 3.0F},
      .drag_handle_padding = EdgeInsets::Symmetric(0.0F, 10.0F),
      .hidden_opacity = 1.0F,
      .enter = Timing(motion, motion.gentle),
      .exit = Timing(motion, TweenSpec{motion.normal, motion.exit}),
      .settle_motion = Timing(motion, motion.gentle),
      .scrim_motion = Scrim(motion),
  });
  const auto popup = Reveal(motion, 0.0F, 0.97F);
  definition.Set(PopupStyle{.motion = popup});
  definition.Set(MenuStyle{
      .surface = paper,
      .foreground = c.on_surface,
      .shortcut_foreground = c.on_surface_variant,
      .icon_tint = c.secondary,
      .item_indication = theme.interactions.indication,
      .separator_color = Fade(c.on_surface, 0.17F),
      .separator_mode = MenuSeparatorMode::BetweenSections,
      .separator_padding = EdgeInsets::Symmetric(8.0F, 3.0F),
      .content_padding = EdgeInsets::All(6.0F),
      .item_corner_radii = CornerRadii{theme.shapes.small},
      .maximum_height = 320.0F,
      .motion = popup,
  });
  const auto message = Reveal(motion, 10.0F, 1.0F);
  definition.Set(ToastStyle{.surface = notice, .text_style = {body, c.inverse_on_surface}, .motion = message});
  definition.Set(TooltipStyle{.surface = notice, .text_style = {body, c.inverse_on_surface}});
  definition.Set(SnackBarStyle{
      .surface = notice,
      .message_style = {body, c.inverse_on_surface},
      .action_text_style = {label, c.on_secondary},
      .action_background = MarkFill(Mark::Wash, c.secondary),
      .action_indication = Feedback(theme, c.on_secondary),
      .motion = message,
  });
}

void SetEditors(ThemeDefinition& definition, const ThemeSpec& theme) {
  const auto& c = theme.colors;
  const auto& type = theme.typography;
  const Color disabled = Fade(c.on_surface, theme.interactions.disabled_opacity);
  const TextStyle helper{Font::FromFamily(type.family, type.body_small), c.error};
  const auto border = MarkFill(Mark::Field, c.on_surface, 0.62F);
  const auto washed = MarkFill(Mark::Wash, c.on_surface, 0.07F);
  const auto editor = [&](VisualFill fill, Color line, CornerRadii corners) {
    return TextFieldVariantStyle{
        .background = std::move(fill),
        .disabled_background = washed,
        .border = line,
        .hovered_border = c.on_surface_variant,
        .focused_border = c.on_surface,
        .disabled_border = Fade(c.on_surface, 0.18F),
        .corner_radii = corners,
        .minimum_height = 42.0F,
    };
  };
  const Font body = Font::FromFamily(type.family, type.body_medium);
  TextFieldStyle field{
      .variant = TextFieldVariant::Outlined,
      .label_placement = TextFieldLabelPlacement::Above,
      .standard = editor(Color::Transparent(), c.outline, {}),
      .filled = editor(washed, c.outline, CornerRadii::Top(theme.shapes.small)),
      .outlined = editor(border, Color::Transparent(), CornerRadii{theme.shapes.small}),
      .text_style = {body, c.on_surface},
      .label_style = {body, c.on_surface_variant},
      .floating_label_style = {Font::FromFamily(type.family, type.body_small), c.on_surface_variant},
      .placeholder_style = {body, c.on_surface_variant},
      .disabled_text = disabled,
      .focused_label = c.on_surface,
      .disabled_label = disabled,
      .error_label = c.error,
      .disabled_placeholder = disabled,
      .disabled_supporting_text = disabled,
      .leading_icon = c.on_surface_variant,
      .focused_leading_icon = c.on_surface,
      .disabled_leading_icon = disabled,
      .error_leading_icon = c.error,
      .trailing_icon = c.on_surface_variant,
      .focused_trailing_icon = c.on_surface,
      .disabled_trailing_icon = disabled,
      .error_trailing_icon = c.error,
      .selection = Fade(c.secondary, 0.23F),
      .caret = c.secondary,
      .error_caret = c.error,
      .composition = c.on_surface,
      .padding = EdgeInsets::Symmetric(14.0F, 9.0F),
      .label_animation_duration = theme.motion.reduced_motion ? 0.0 : theme.motion.fast,
      .caret_blink_interval = theme.motion.reduced_motion ? 0.0 : 0.5,
      .validation_error = c.error,
      .validation_text_style = helper,
  };
  definition.Set(std::move(field));
  definition.Set(SpinBoxStyle{
      .minimum_height = 42.0F,
      .button_foreground = c.on_surface_variant,
      .hovered_button_foreground = c.on_surface,
      .pressed_button_foreground = c.secondary,
      .disabled_button_foreground = disabled,
      .button_hover_background = Fade(c.on_surface, 0.08F),
      .button_press_background = Fade(c.secondary, 0.14F),
      .divider = Fade(c.on_surface, 0.18F),
      .affix_foreground = c.on_surface_variant,
      .disabled_affix_foreground = disabled,
  });
  definition.Set(ComboBoxStyle{
      .popup_surface = Paper(theme),
      .foreground = c.on_surface,
      .active_item_background = Fade(c.on_surface, 0.10F),
      .popup_padding = EdgeInsets::All(5.0F),
      .item_corner_radii = CornerRadii{theme.shapes.small},
      .item_indication = theme.interactions.indication,
  });
  definition.Set(SelectStyle{
      .background = MarkFill(Mark::Field, c.on_surface),
      .foreground = c.on_surface,
      .border = Border{Color::Transparent(), 0.0F},
      .focused_border = Border{c.on_surface, 1.5F},
      .indicator = c.on_surface,
      .popup_surface = Paper(theme),
      .active_item_background = Fade(c.on_surface, 0.08F),
      .selected_item_background = Fade(c.on_surface, 0.14F),
      .validation_error = c.error,
      .validation_text_style = helper,
      .popup_padding = EdgeInsets::All(4.0F),
      .minimum_height = 42.0F,
      .corner_radii = CornerRadii{theme.shapes.small},
      .item_corner_radii = CornerRadii{theme.shapes.small},
      .indication = theme.interactions.indication,
      .item_indication = theme.interactions.indication,
  });
}

void SetPickers(ThemeDefinition& definition, const ThemeSpec& theme) {
  const auto& c = theme.colors;
  const auto& type = theme.typography;
  const auto paper = MarkFill(Mark::Paper, c.surface);
  const auto muted = Fade(c.on_surface, theme.interactions.disabled_opacity);
  const TextStyle body{Font::FromFamily(type.family, type.body_medium), c.on_surface};
  const TextStyle caption{Font::FromFamily(type.family, type.body_small), c.on_surface_variant};
  const TextStyle validation{Font::FromFamily(type.family, type.body_small), c.error};
  definition.Set(DatePickerStyle{
      .background = paper,
      .foreground = c.on_surface,
      .secondary_foreground = c.on_surface_variant,
      .disabled_foreground = muted,
      .selected_background = c.secondary,
      .selected_foreground = c.on_secondary,
      .hover_background = Fade(c.on_surface, 0.10F),
      .border = {},
      .validation_error = c.error,
      .title_style = {Font::FromFamily(type.family, type.body_large).WithWeight(type.title_weight), c.on_surface},
      .weekday_style = caption,
      .day_style = body,
      .label_style = body,
      .validation_text_style = validation,
      .corner_radii = CornerRadii{theme.shapes.small},
      .selection_corner_radius = theme.shapes.small,
  });
  definition.Set(TimePickerStyle{
      .background = paper,
      .dial_background = MarkFill(Mark::Drop, c.on_surface, 0.07F),
      .foreground = c.on_surface,
      .disabled_foreground = muted,
      .selected_background = c.secondary,
      .selected_foreground = c.on_secondary,
      .field_background = MarkFill(Mark::Wash, c.on_surface, 0.09F),
      .selected_field_background = MarkFill(Mark::Wash, c.primary),
      .selected_field_foreground = c.on_primary,
      .selected_period_background = MarkFill(Mark::Wash, c.secondary),
      .selected_period_foreground = c.on_secondary,
      .period_border = Border{c.outline, 1},
      .hand = c.secondary,
      .border = {},
      .validation_error = c.error,
      .header_style = {Font::FromFamily(type.family, type.headline_small), c.on_surface},
      .period_style = caption,
      .dial_style = body,
      .label_style = body,
      .validation_text_style = validation,
      .corner_radii = CornerRadii{theme.shapes.small},
  });
}

void SetIndicators(ThemeDefinition& definition, const ThemeSpec& theme) {
  const auto& c = theme.colors;
  const auto& motion = theme.motion;
  const Color disabled = Fade(c.on_surface, theme.interactions.disabled_opacity);
  const Color track = Fade(c.on_surface, 0.21F);
  definition.Set(CheckboxStyle{
      .minimum_interactive_size = 36.0F,
      .state_layer_size = 32.0F,
      .checked_background = MarkFill(Mark::Check, c.primary),
      .checkmark = c.on_primary,
      .unchecked_border = {Fade(c.on_surface, 0.72F), 1.0F},
      .disabled_checked_background = disabled,
      .disabled_checkmark = c.background,
      .disabled_unchecked_border = {disabled, 1.5F},
      .corner_radii = CornerRadii{3.0F},
  });
  definition.Set(RadioButtonStyle{
      .minimum_interactive_size = 36.0F,
      .state_layer_size = 32.0F,
      .selected_color = c.primary,
      .unselected_color = c.on_surface,
      .disabled_selected_color = disabled,
      .disabled_unselected_color = disabled,
      .border_width = 1.15F,
      .dot_radius = 5.0F,
      .animation_duration = motion.reduced_motion ? 0.0 : motion.fast,
  });
  definition.Set(SwitchStyle{
      .width = 46.0F,
      .minimum_interactive_height = 36.0F,
      .unchecked_track = Fade(c.on_surface, 0.14F),
      .checked_track = Fade(c.primary, 0.68F),
      .unchecked_thumb = theme.brightness == ThemeBrightness::Dark ? c.on_surface : c.surface,
      .checked_thumb = c.on_primary,
      .unchecked_thumb_radius = 9.0F,
      .checked_thumb_radius = 9.0F,
      .disabled_unchecked_track = Fade(c.on_surface, 0.1F),
      .disabled_checked_track = disabled,
      .disabled_unchecked_thumb = c.surface,
      .disabled_checked_thumb = c.surface,
      .motion = Timing(motion, motion.responsive),
  });
  definition.Set(SliderStyle{
      .track_height = 1.8F,
      .inactive_track = track,
      .active_track = Fade(c.primary, 0.8F),
      .thumb = c.secondary,
      .stop_indicator = c.primary,
      .active_tick = c.on_primary,
      .inactive_tick = c.on_surface,
      .disabled_inactive_track = track,
      .disabled_active_track = disabled,
      .disabled_thumb = disabled,
      .disabled_stop_indicator = disabled,
      .disabled_active_tick = disabled,
      .disabled_inactive_tick = disabled,
      .thumb_width = 13.0F,
      .thumb_height = 13.0F,
      .hovered_thumb_width = 16.0F,
      .hovered_thumb_height = 16.0F,
      .pressed_thumb_width = 22.0F,
      .pressed_thumb_height = 22.0F,
      .focus_ring = theme.interactions.focus_ring,
      .animation_duration = motion.reduced_motion ? 0.0 : motion.fast,
  });
  const ProgressCircleStyle circle{
      .size = 28.0F,
      .track_color = track,
      .indeterminate_track_color = track,
      .indicator_color = c.secondary,
      .track_gap = 1.5F,
      .indeterminate_motion = ProgressCircleIndeterminateMotion::PulsingArc,
      .minimum_indeterminate_arc_fraction = 0.12F,
      .maximum_indeterminate_arc_fraction = 0.65F,
      .animation_duration = motion.reduced_motion ? 0.0 : 0.9,
  };
  definition.Set(circle);
  definition.Set(RefreshBoxStyle{
      .indicator = circle,
      .container_color = c.surface,
      .settle_motion = TweenSpec{motion.reduced_motion ? 0.0 : motion.normal, motion.enter},
  });
  definition.Set(ProgressBarStyle{
      .height = 5.0F,
      .track_color = track,
      .indicator = LinearGradient{.stops = {{0, c.primary}, {0.65F, Fade(c.primary, 0.9F)},
                                            {1, Fade(c.primary, 0.48F)}}},
      .corner_radius = 1.0F,
      .track_gap = 2.0F,
      .animation_duration = motion.reduced_motion ? 0.0 : 1.2,
  });
}

void SetNavigation(ThemeDefinition& definition, const ThemeSpec& theme) {
  const auto& c = theme.colors;
  const auto& type = theme.typography;
  const auto& motion = theme.motion;
  const auto disabled = Fade(c.on_surface, theme.interactions.disabled_opacity);
  const auto line = Fade(c.on_surface, 0.16F);
  const auto label = Font::FromFamily(type.family, type.label_large);
  const auto paper = MarkFill(Mark::Paper, c.surface);
  const auto selection = Timing(motion, motion.responsive);
  definition.Set(TreeViewStyle{
      .background = paper,
      .foreground = c.on_surface,
      .disabled_foreground = disabled,
      .selected_background = Fade(c.secondary, 0.11F),
      .active_background = Fade(c.on_surface, 0.05F),
      .focus_indicator = c.secondary,
      .indent_guide = Fade(c.secondary, 0.32F),
      .show_indent_guides = true,
      .item_extent = 34.0F,
      .item_spacing = 2.0F,
      .item_inset = 4.0F,
      .indicator_size = 16.0F,
      .item_corner_radii = CornerRadii{theme.shapes.small},
      .disclosure_motion = TweenSpec{motion.reduced_motion ? 0.0 : motion.fast, motion.standard},
      .indication = theme.interactions.indication,
  });
  definition.Set(BreadcrumbStyle{
      .item_text_style = {label, c.on_surface_variant},
      .current_text_style = {label.WithWeight(type.label_weight), c.on_surface},
      .hovered_foreground = c.secondary,
      .disabled_foreground = disabled,
      .hover_background = Fade(c.on_surface, 0.08F),
      .press_background = Fade(c.on_surface, 0.14F),
      .separator_color = c.secondary,
      .item_corner_radii = CornerRadii{theme.shapes.small},
      .indication = theme.interactions.indication,
  });
  definition.Set(ScrollBarStyle{
      .thickness = 5.0F,
      .fade_in_duration = motion.reduced_motion ? 0.0F : static_cast<float>(motion.fast),
      .fade_out_duration = motion.reduced_motion ? 0.0F : static_cast<float>(motion.normal),
      .thumb_color = Fade(c.on_surface, 0.44F),
  });
  definition.Set(TopAppBarStyle{
      .surface = {.background = paper, .border = Border::Bottom(line)},
      .title_style = {Font::FromFamily(FontFamily::Named("serif"), type.title_large)
                          .WithWeight(type.title_weight), c.on_surface},
      .height = 56.0F,
  });
  definition.Set(NavigationBarStyle{
      .surface = {.background = paper, .border = Border::Top(line)},
      .label_style = {Font::FromFamily(type.family, type.body_small), c.on_surface_variant},
      .selected_content = c.secondary,
      .disabled_content = disabled,
      .indicator = c.secondary_container,
      .indicator_corner_radius = theme.shapes.small,
      .sliding_indicator = true,
      .indication = theme.interactions.indication,
      .selection_animation = selection,
  });
  definition.Set(NavigationPaneStyle{
      .surface = {.background = paper},
      .label_style = {label, c.on_surface_variant},
      .selected_content = c.secondary,
      .disabled_content = disabled,
      .indicator = c.secondary_container,
      .indicator_corner_radius = theme.shapes.small,
      .indicator_accent_bar = c.secondary,
      .sliding_indicator = true,
      .indication = theme.interactions.indication,
      .selection_animation = selection,
  });
  DrawerStyle drawer{
      .surface = Paper(theme),
      .scrim = c.scrim,
      .corner_radius = theme.shapes.small,
      .motion = std::nullopt,
  };
  if (!motion.reduced_motion) {
    drawer.motion = DrawerMotion{motion.gentle, TweenSpec{motion.normal, motion.exit}, Scrim(motion)};
  }
  definition.Set(std::move(drawer));
  if (motion.reduced_motion) definition.Set(NavigationStyle{});
}

struct ProgressMark {
  class Extension;
  Bitmap stroke;
  Bitmap track;
  float fraction;

  bool operator==(const ProgressMark&) const = default;
};

class ProgressMark::Extension final : public NodeExtension {
public:
  Extension(ViewNode&, const ProgressMark& mark) : mark_(mark) {}

  void Update(ViewNode&, const ProgressMark& mark) {
    if (mark_ != mark) {
      mark_ = mark;
      InvalidateInterceptedPaint();
    }
  }

  PaintScope PaintInterceptScope() const noexcept override { return PaintScope::Self; }

  void InterceptPaint(ViewNode& node, PaintInterceptContext& context) const override {
    auto& paint = context.ReplaceForeground();
    auto bounds = node.Bounds();
    if (bounds.IsEmpty()) {
      return;
    }
    const float height = std::min(7.0F, bounds.height);
    paint.DrawImage(mark_.track, {bounds.x, bounds.y + (bounds.height - height) / 2, bounds.width, height});
    bounds.width *= mark_.fraction;
    if (bounds.width > 0) {
      paint.DrawImage(mark_.stroke, bounds);
    }
  }

private:
  ProgressMark mark_;
};

} // namespace

huxerui::ThemeSpec InkThemeSpec(huxerui::ThemeBrightness brightness) {
  const bool dark = brightness == ThemeBrightness::Dark;
  ThemeSpec theme = dark ? HuxerDarkThemeSpec() : HuxerLightThemeSpec();
  const Color paper = dark ? Color::Rgb(24, 28, 28) : Color::Rgb(249, 247, 241);
  const Color ink = dark ? Color::Rgb(241, 237, 226) : Color::Rgb(31, 33, 32);
  const Color seal = dark ? Color::Rgb(240, 129, 104) : Color::Rgb(164, 54, 32);
  const Color wash = dark ? Color::Rgb(48, 52, 51) : Color::Rgb(235, 231, 222);
  theme.colors = {
      .primary = ink,
      .on_primary = paper,
      .primary_container = wash,
      .on_primary_container = ink,
      .secondary = seal,
      .on_secondary = paper,
      .secondary_container = dark ? Color::Rgb(73, 41, 34) : Color::Rgb(247, 224, 215),
      .on_secondary_container = seal,
      .tertiary_container = wash,
      .on_tertiary_container = ink,
      .background = paper,
      .surface = dark ? Color::Rgb(36, 40, 39) : Color::Rgb(255, 253, 248),
      .surface_container_low = paper,
      .surface_container = wash,
      .surface_container_high = dark ? Color::Rgb(55, 59, 58) : Color::Rgb(228, 224, 215),
      .surface_container_highest = dark ? Color::Rgb(66, 70, 69) : Color::Rgb(219, 215, 205),
      .on_surface = ink,
      .on_surface_variant = dark ? Color::Rgb(186, 187, 178) : Color::Rgb(99, 99, 92),
      .outline = Fade(ink, 0.44F),
      .inverse_surface = ink,
      .inverse_on_surface = paper,
      .scrim = Color::Rgb(0, 0, 0, dark ? 0.54F : 0.28F),
      .error = dark ? Color::Rgb(255, 139, 118) : Color::Rgb(166, 40, 25),
  };
  theme.typography.body_medium = 15.0F;
  theme.typography.label_large = 15.0F;
  theme.typography.title_large = 22.0F;
  theme.shapes = {3, 5, 8, 12, 16, 10000};
  theme.interactions.indication = Feedback(theme, ink);
  theme.interactions.focus_ring = FocusRing{seal, 2.0F, 2.0F};
  return theme;
}

huxerui::ThemeDefinition InkThemeDefinition(const huxerui::ThemeSpec& spec) {
  auto tokens = spec;
  // Callers can enable reduced motion after InkThemeSpec has built the feedback layers.
  if (tokens.motion.reduced_motion) {
    auto& feedback = tokens.interactions.indication;
    for (auto* layer : {&feedback.focus, &feedback.hover, &feedback.press}) {
      if (*layer) {
        (*layer)->enter = SnapSpec{};
        (*layer)->exit = SnapSpec{};
      }
    }
    if (feedback.ripple) {
      feedback.ripple->expansion = SnapSpec{};
      feedback.ripple->fade_out = SnapSpec{};
    }
  }
  auto definition = HuxerThemeDefinition(tokens, {.glass = false});
  SetControls(definition, tokens);
  SetEditors(definition, tokens);
  SetIndicators(definition, tokens);
  SetPickers(definition, tokens);
  SetLayers(definition, tokens);
  SetNavigation(definition, tokens);
  definition.Set(SurfaceStyle{
      .background = tokens.colors.surface,
      .corner_radii = CornerRadii{tokens.shapes.medium},
  });
  return definition;
}

[[huxerui::composable]]
huxerui::View InkTheme(huxerui::View content, std::optional<huxerui::ThemeBrightness> brightness) {
  const auto appearance = brightness ? *brightness : UseSystemThemeBrightness();
  return Theme {InkThemeDefinition(InkThemeSpec(appearance)), content};
}

void Outlined::Configure(huxerui::ModifierContext& context) const {
  const auto& theme = context.GetEnvironment<ThemeSpec>();
  context.Apply(Background(MarkFill(Mark::Outline, theme.colors.on_surface)),
                Foreground(theme.colors.on_surface), theme.interactions.indication);
}

void BrushTreeItem::Configure(huxerui::ModifierContext& context) const {
  if (!selected) return;
  const auto& colors = context.GetEnvironment<ThemeSpec>().colors;
  context.Apply(Background(MarkFill(Mark::Wash, colors.primary, 0.16F)));
}

[[huxerui::composable]]
huxerui::View Heading(huxerui::StringVariant text, huxerui::FontFamily family) {
  const auto& theme = UseTheme();
  return Text(text, TextRole::Title).Style({
      Font::FromFamily(family, theme.typography.title_large).WithWeight(theme.typography.title_weight),
      theme.colors.on_surface,
  }).LineHeight(LineHeight::Multiple(1.35F));
}

huxerui::TextSpanStyle SealStyle(const huxerui::ThemeSpec& theme) {
  return {
      .font_family = FontFamily::Named("serif"),
      .font_weight = theme.typography.label_weight,
      .foreground = theme.colors.on_secondary_container,
      .background = TextSpanBackground{
          .color = theme.colors.secondary_container,
          .border_color = theme.colors.secondary,
          .border_width = 1.0F,
          .corner_radius = theme.shapes.extra_small,
          .outset = EdgeInsets::Symmetric(3.0F, 1.0F),
      },
  };
}

[[huxerui::composable]]
huxerui::View BrushProgress(float progress) {
  const auto& colors = UseTheme().colors;
  const auto& style = UseEnvironment<ProgressBarStyle>();
  const float fraction = std::isnan(progress) ? 0.0F : std::clamp(progress, 0.0F, 1.0F);
  // Keep native range semantics and replace only this bar's foreground drawing.
  return ProgressBar(fraction).With(
      Frame{.height = 19.0F},
      ProgressMark{Pigment(Mark::Sweep, colors.primary), Pigment(Mark::Line, style.track_color), fraction}
  );
}

} // namespace ink
