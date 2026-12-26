#pragma once

#include <optional>

#include <huxerui/environment.h>
#include <huxerui/modifier.h>
#include <huxerui/resource.h>
#include <huxerui/text.h>
#include <huxerui/theme.h>
#include <huxerui/view.h>

namespace ink {

/// Ink brush icons for Image, IconButton, menu items and text fields.
/// Use Image(ink::icons::brush).Tint(UseTheme().colors.primary) for a standalone icon.
struct icons {
  static const huxerui::ImageResource& add;
  static const huxerui::ImageResource& attachment;
  static const huxerui::ImageResource& back;
  static const huxerui::ImageResource& bamboo;
  static const huxerui::ImageResource& bell;
  static const huxerui::ImageResource& birds;
  static const huxerui::ImageResource& boat;
  static const huxerui::ImageResource& bookmark;
  static const huxerui::ImageResource& bridge;
  static const huxerui::ImageResource& brush;
  static const huxerui::ImageResource& check;
  static const huxerui::ImageResource& close;
  static const huxerui::ImageResource& collapse;
  static const huxerui::ImageResource& copy;
  static const huxerui::ImageResource& crane;
  static const huxerui::ImageResource& cut;
  static const huxerui::ImageResource& document;
  static const huxerui::ImageResource& down;
  static const huxerui::ImageResource& download;
  static const huxerui::ImageResource& edit;
  static const huxerui::ImageResource& error;
  static const huxerui::ImageResource& expand;
  static const huxerui::ImageResource& fan;
  static const huxerui::ImageResource& file;
  static const huxerui::ImageResource& folder;
  static const huxerui::ImageResource& folder_open;
  static const huxerui::ImageResource& fullscreen;
  static const huxerui::ImageResource& help;
  static const huxerui::ImageResource& hidden;
  static const huxerui::ImageResource& home;
  static const huxerui::ImageResource& image;
  static const huxerui::ImageResource& info;
  static const huxerui::ImageResource& koi;
  static const huxerui::ImageResource& left;
  static const huxerui::ImageResource& lotus;
  static const huxerui::ImageResource& maximize;
  static const huxerui::ImageResource& menu;
  static const huxerui::ImageResource& minimize;
  static const huxerui::ImageResource& moon;
  static const huxerui::ImageResource& more;
  static const huxerui::ImageResource& mountain;
  static const huxerui::ImageResource& paste;
  static const huxerui::ImageResource& pavilion;
  static const huxerui::ImageResource& pine;
  static const huxerui::ImageResource& plum;
  static const huxerui::ImageResource& redo;
  static const huxerui::ImageResource& refresh;
  static const huxerui::ImageResource& reset;
  static const huxerui::ImageResource& restore;
  static const huxerui::ImageResource& right;
  static const huxerui::ImageResource& save;
  static const huxerui::ImageResource& scroll;
  static const huxerui::ImageResource& seal;
  static const huxerui::ImageResource& search;
  static const huxerui::ImageResource& settings;
  static const huxerui::ImageResource& share;
  static const huxerui::ImageResource& sun;
  static const huxerui::ImageResource& tea;
  static const huxerui::ImageResource& trash;
  static const huxerui::ImageResource& undo;
  static const huxerui::ImageResource& up;
  static const huxerui::ImageResource& upload;
  static const huxerui::ImageResource& visible;
  static const huxerui::ImageResource& warning;
};

/// Returns paper, ink and cinnabar tokens for the requested appearance.
huxerui::ThemeSpec InkThemeSpec(huxerui::ThemeBrightness brightness = huxerui::ThemeBrightness::Light);

/// Builds a complete theme from customized tokens. The primary color supplies the brush pigment.
/// @code
/// auto tokens = ink::InkThemeSpec();
/// tokens.typography.body_medium = 16.0F;
/// return huxerui::Theme {ink::InkThemeDefinition(tokens), Content()};
/// @endcode
huxerui::ThemeDefinition InkThemeDefinition(const huxerui::ThemeSpec& tokens);

/// Provides Ink to a subtree. Omit brightness to follow the current window's system preference.
/// @code
/// return ink::InkTheme(Content(), huxerui::ThemeBrightness::Dark);
/// @endcode
huxerui::View InkTheme(huxerui::View content, std::optional<huxerui::ThemeBrightness> brightness = {});

/// Draws an ink outline in place of the filled surface of a standard Button.
/// @code
/// Button("Cancel").With(ink::Outlined{});
/// @endcode
struct Outlined {
  /// Resolves the outline and label against the current theme.
  void Configure(huxerui::ModifierContext& context) const;

  bool operator==(const Outlined&) const = default;
};

/// Displays a serif title while leaving the surrounding controls in their inherited UI font.
/// Named families use the host's fallback if the requested face is unavailable.
huxerui::View Heading(huxerui::StringVariant text,
                      huxerui::FontFamily family = huxerui::FontFamily::Named("serif"));

/// A cinnabar capsule for an inline TextSpan. Pass UseTheme() from the surrounding scope.
huxerui::TextSpanStyle SealStyle(const huxerui::ThemeSpec& theme);

/// Draws a cinnabar brush line under each visible line of a Text view.
struct BrushUnderline {
  void Configure(huxerui::ModifierContext& context) const;

  bool operator==(const BrushUnderline&) const = default;
};

/// Paints an ink wash behind selected TreeView content. Pass the same selection as TreeItemInfo.
struct BrushTreeItem {
  bool selected;

  void Configure(huxerui::ModifierContext& context) const;

  bool operator==(const BrushTreeItem&) const = default;
};

/// Adds a dry-ink outline to a labeled native checkbox. Use OnChanged to accept a proposal.
huxerui::Checkbox BrushCheckbox(huxerui::StringVariant label, bool checked);

/// Adds a hand-painted ring to a labeled native radio button.
huxerui::RadioButton BrushRadioButton(huxerui::StringVariant label, bool selected);

/// Adds a stippled wash beneath a labeled native switch and its moving thumb.
huxerui::Switch BrushSwitch(huxerui::StringVariant label, bool checked);

/// Adds a tapered track and cinnabar thumb to a native slider.
/// Supply the range here so the brush and the interactive track use the same coordinates.
/// @code
/// ink::BrushSlider(size, 8.0F, 48.0F).Step(1.0F).OnChanged([size](float next) { size = next; });
/// @endcode
huxerui::Slider BrushSlider(float value, float minimum = 0.0F, float maximum = 1.0F);

/// Adds a brush stroke between the two native handles, including after Range and MinSeparation.
huxerui::RangeSlider BrushRangeSlider(float start, float end);

/// Displays determinate progress with a dry-brush edge, retaining native progress semantics.
/// Values are clamped to [0, 1], with NaN treated as zero.
huxerui::View BrushProgress(float progress);

} // namespace ink
