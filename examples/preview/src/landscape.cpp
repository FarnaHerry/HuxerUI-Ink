#include "landscape.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <utility>

#include <huxerui/paint.h>

namespace preview {
namespace {

using namespace huxerui;

Color Wash(Color pigment, float amount) {
  pigment.alpha *= amount;
  return pigment;
}

// The same mountain contours are used for every palette and density.
void Ridge(PaintContext& paint, Size size, std::initializer_list<Point> peaks, Color ink, float base) {
  std::uint32_t seed = 317;
  auto noise = [&] {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>(seed >> 8) / 16777216.0F - 0.5F;
  };
  const float bottom = base * size.height;
  // Use a unit-height gradient in local coordinates. This also keeps the Web
  // canvas gradient aligned with the path when its paint transform is restored.
  const float top = std::min_element(peaks.begin(), peaks.end(), [](Point a, Point b) {
    return a.y < b.y;
  })->y * size.height;
  const float depth = bottom - top;
  Path ridge;
  ridge.MoveTo({peaks.begin()->x * size.width, 1});
  float grain = 0;
  for (auto p = peaks.begin(); p + 1 != peaks.end(); ++p) {
    const int steps = std::max(1, static_cast<int>((p[1].x - p->x) * size.width));
    for (int i = 0; i < steps; ++i) {
      const float t = static_cast<float>(i) / steps;
      grain = grain * 0.89F + noise() * 2.5F;
      const float x = std::lerp(p->x, p[1].x, t) * size.width;
      const float y = std::lerp(p->y, p[1].y, t) * size.height;
      ridge.LineTo({x, (y + grain + noise() * 1.6F - top) / depth});
    }
  }
  ridge.LineTo({(peaks.end() - 1)->x * size.width, 1}).Close();
  paint.PushTransform(Transform2D{.m22 = depth, .translate_y = top});
  paint.FillPath(std::move(ridge), LinearGradient{
      .start = {0, 0}, .end = {0, 1},
      .stops = {{0, ink}, {0.52F, Wash(ink, 0.67F)}, {1, Wash(ink, 0)}},
  }, Rect{0, 0, size.width, 1});
  paint.PopTransform();
}

void MoonHalo(PaintContext& paint, Point center, float radius, Color light) {
  const float halo = radius * 2.2F;
  paint.PushTransform(Transform2D{.m11 = 2 * halo, .m22 = 2 * halo,
                                  .translate_x = center.x - halo, .translate_y = center.y - halo});
  paint.DrawRect({0, 0, 1, 1}, RadialGradient{.stops = {{0, Wash(light, 0.15F)}, {1, Wash(light, 0)}}});
  paint.PopTransform();
}

void Boat(PaintContext& paint, Point origin, float scale, Color ink) {
  const auto at = [=](float x, float y) { return Point{origin.x + x * scale, origin.y + y * scale}; };
  Path hull;
  hull.MoveTo(at(-31, -6)).QuadraticTo(at(0, 1), at(32, -5))
      .LineTo(at(22, 1)).LineTo(at(-21, 1)).Close();
  paint.FillPath(std::move(hull), ink);
  // Keep the figure upright on the centerline and the pole clear of the brim.
  Path robe;
  robe.MoveTo(at(-3, -17)).QuadraticTo(at(0, -19), at(3, -17))
      .LineTo(at(5, -14)).LineTo(at(10, -15)).LineTo(at(9, -12))
      .LineTo(at(3, -10)).LineTo(at(5, -2)).LineTo(at(-5, -2))
      .LineTo(at(-3, -10)).LineTo(at(-5, -9)).Close();
  paint.FillPath(std::move(robe), ink);
  paint.DrawLine(at(10, -18), at(10, 6), ink, {.width = 1.2F * scale});
  paint.DrawCircle(at(0, -19.5F), 2.5F * scale, ink);
  Path hat;
  hat.MoveTo(at(-9, -21)).LineTo(at(0, -27)).LineTo(at(9, -21))
      .QuadraticTo(at(0, -19.5F), at(-9, -21)).Close();
  paint.FillPath(std::move(hat), ink);
  for (int i = 0; i < 5; ++i) {
    const float y = 4 + i * 3;
    paint.DrawLine(at(-28 + i * 5, y), at(25 - i * 3, y), Wash(ink, 0.28F - i * 0.05F), {.width = scale});
  }
}

} // namespace

huxerui::View Landscape(const ThemeSpec& theme, float density, bool wide) {
  const bool dark = theme.brightness == ThemeBrightness::Dark;
  const auto sky_light = dark ? theme.colors.on_surface : Wash(theme.colors.secondary, 0.88F);
  const auto ink = Wash(theme.colors.primary, density);
  return Canvas([=](PaintContext& paint, Size size) {
    if (size.width <= 0 || size.height <= 0) return;
    const Point center{size.width * 0.62F, size.height * (wide ? 0.29F : 0.42F)};
    const float radius = size.height * (wide ? 0.09F : 0.063F);
    if (dark) MoonHalo(paint, center, radius, sky_light);
    paint.DrawCircle(center, radius, sky_light);
    // Reserve space for the inscription above the landscape on compact screens.
    const float top = wide ? 0 : size.height * 0.36F;
    size.height -= top;
    paint.PushTransform(Transform2D{.translate_y = top});
    Ridge(paint, size, {{0, .79F}, {.2F, .70F}, {.32F, .74F}, {.46F, .47F}, {.49F, .51F},
          {.54F, .38F}, {.6F, .54F}, {.68F, .33F}, {.74F, .46F}, {.91F, .22F}, {1, .43F}},
          Wash(ink, 0.27F), .84F);
    Ridge(paint, size, {{.20F, .85F}, {.26F, .78F}, {.44F, .66F}, {.51F, .53F}, {.55F, .61F}, {.63F, .49F},
          {.69F, .57F}, {.76F, .31F}, {.78F, .34F}, {.83F, .14F}, {.85F, .19F},
          {.87F, .15F}, {.95F, .39F}, {1, .29F}}, Wash(ink, 0.56F), .85F);
    Ridge(paint, size, {{0, .63F}, {.06F, .71F}, {.09F, .69F}, {.14F, .8F}, {.25F, .84F},
          {.32F, .91F}, {.43F, .95F}, {.5F, 1}}, Wash(ink, 0.59F), 1);
    Ridge(paint, size, {{.48F, 1}, {.56F, .92F}, {.69F, .79F}, {.72F, .72F}, {.77F, .67F},
          {.79F, .68F}, {.85F, .48F}, {.89F, .52F}, {.95F, .31F}, {1, .18F}}, ink, 1);
    Boat(paint, {size.width * 0.50F, size.height * 0.84F}, wide ? 1.0F : 0.66F, ink);
    paint.PopTransform();
  });
}

} // namespace preview
