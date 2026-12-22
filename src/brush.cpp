#include "brush.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace ink::detail {
namespace {

// Coordinate noise keeps the fibers stationary across resizes and recompositions.
float Grain(std::uint32_t x, std::uint32_t y) {
  auto bits = x * 0x9E3779B9U + y * 0x85EBCA6BU;
  bits = (bits ^ (bits >> 16)) * 0x7FEB352DU;
  bits = (bits ^ (bits >> 15)) * 0x846CA68BU;
  return static_cast<float>(bits >> 16) / 65535.0F;
}

float Deposit(float depth, float grain, float fiber) {
  // A diffuse outer wash and a narrow tide line surround the denser pigment.
  const float wet = std::clamp(0.5F + depth * 0.46F, 0.0F, 1.0F);
  const float halo = std::clamp(1.0F + depth * 0.18F, 0.0F, 1.0F);
  return wet * (1.0F - 0.24F * grain * fiber) + (1.0F - wet) * halo * (0.12F + 0.24F * fiber);
}

float Coverage(Mark mark, int x, int y, int width, int height) {
  const float u = (x + 0.5F) / width;
  const float v = (y + 0.5F) / height;
  const float grain = Grain(x, y);
  const float bristle = Grain(17, y / 2);
  const float edge_x = std::min(u, 1 - u) * width;
  const float edge_y = std::min(v, 1 - v) * height;
  const float fiber = Grain(x / 6, y / 5);
  const float wobble = 4.0F * (fiber - 0.5F) + 2.5F * (grain - 0.5F);
  const float cx = x + 0.5F - width / 2.0F;
  const float cy = y + 0.5F - height / 2.0F;

  if (mark == Mark::Track || mark == Mark::Drop || mark == Mark::Ring) {
    const float stem = std::max(0.0F, std::abs(cx) - (width - height) * 0.5F);
    const float angle = std::atan2(cy, cx);
    const float contour = 1.5F * std::sin(3 * angle) + 0.9F * std::cos(7 * angle) + wobble;
    const float depth = 41.0F - std::hypot(stem, cy) + contour;
    if (mark == Mark::Ring) {
      const float weight = 7.0F + 2.5F * std::sin(angle - 0.7F) + 1.2F * std::cos(5 * angle);
      return Deposit(std::min(depth, weight - depth), grain, fiber);
    }
    const float dry = grain > 0.82F && fiber < 0.25F ? 0.55F : 1.0F;
    return Deposit(depth, grain, fiber) * dry * (0.82F + 0.18F * Grain(x / 13, y / 11));
  }
  if (mark == Mark::Line || mark == Mark::Sweep) {
    const float axis = cy + 2.1F * std::sin(u * 11) + 1.2F * std::sin(u * 25);
    const float weight = mark == Mark::Line ? 31.0F - 17.0F * u : 39.0F - 6.0F * u;
    const float pressure = weight + 3.0F * std::sin(u * 19.0F) + 1.6F * wobble;
    const float tip = mark == Mark::Sweep ? 0.7F + 0.18F * Grain(21, y / 5) + 0.12F * bristle : 0.98F;
    const float end = (tip - u) * width + 3.0F * wobble;
    const float start = (x + wobble) * 2.5F - std::abs(cy) * 0.6F;
    const float depth = std::min({pressure - std::abs(axis), start, end});
    const float dry = std::clamp((u - 0.52F) * 2.2F, 0.0F, 1.0F);
    return Deposit(depth, grain, fiber) * (1 - dry * 0.86F * bristle);
  }
  const float radius = mark == Mark::Square ? 10.0F : 15.0F;
  const float dx = std::max(radius - edge_x, 0.0F);
  const float dy = std::max(radius - edge_y, 0.0F);
  const float distance = std::max(0.0F, std::min(edge_x, edge_y) - radius) + radius - std::hypot(dx, dy);
  const float fibers = Grain(x / 5, y / 3);
  const float margin = distance - 0.8F * fibers - 1.3F * grain;
  const float edge = std::clamp(margin, 0.0F, 1.0F);

  if (mark == Mark::Check) {
    return Deposit(distance - 4.0F + wobble, grain, fiber) * (0.88F + 0.12F * fiber);
  }
  if (mark == Mark::Square) {
    const float outer = distance - 5.0F + wobble;
    return Deposit(std::min(outer, 3.8F + 1.7F * fiber - outer), grain, fiber);
  }
  if (mark == Mark::Outline || mark == Mark::Field) {
    // Ink gathers at the corners. Narrow the verticals of wide editor frames before stretching.
    const float thickness = mark == Mark::Field && edge_x < edge_y ? 2.4F : 3.5F;
    const float pool = 2.4F * std::max(0.0F, 1 - (edge_x + edge_y) / 34.0F);
    return edge * std::clamp(thickness + pool + fibers - margin, 0.0F, 1.0F) * (0.78F + 0.22F * grain);
  }

  // Neighboring bristles run dry together. Keep the central label area fully inked.
  const float reach = 0.87F + 0.08F * Grain(31, y / 6) + 0.05F * bristle;
  const float tip = mark == Mark::Stroke ? reach : 0.965F + 0.035F * bristle;
  const float tail = std::clamp((tip - u) * 100 + grain - 0.5F, 0.0F, 1.0F);
  const float tooth = mark == Mark::Stroke ? 0.06F : 0.23F;
  return edge * tail * (1 - tooth * (grain + fibers) * 0.5F);
}

std::byte Channel(float value) {
  return static_cast<std::byte>(std::lround(std::clamp(value, 0.0F, 1.0F) * 255));
}

huxerui::Bitmap Paint(Mark mark, huxerui::Color color) {
  const bool square = mark == Mark::Square || mark == Mark::Drop || mark == Mark::Check || mark == Mark::Ring;
  const bool long_stroke = mark == Mark::Line || mark == Mark::Sweep || mark == Mark::Field;
  const int width = square ? 96 : long_stroke ? 768 : mark == Mark::Track ? 196 : 320;
  const int height = mark == Mark::Paper ? 192 : 96;
  huxerui::Bytes pixels(width * height * 4);
  auto pixel = pixels.begin();
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      if (mark == Mark::Paper) {
        const int edge = std::min({x, y, width - x - 1, height - y - 1});
        const float dust = Grain(x, y) * 0.025F + Grain(x / 6, y / 4) * 0.012F;
        const float rim = edge < 2 ? (0.15F + 0.10F * Grain(x, y)) / (edge + 1) : 0.0F;
        const float tint = color.red > 0.5F ? -1.0F : 1.0F;
        const float delta = tint * (dust + rim);
        *pixel++ = Channel(color.red + delta);
        *pixel++ = Channel(color.green + delta);
        *pixel++ = Channel(color.blue + delta);
        *pixel++ = Channel(color.alpha);
        continue;
      }
      *pixel++ = Channel(color.red);
      *pixel++ = Channel(color.green);
      *pixel++ = Channel(color.blue);
      *pixel++ = Channel(color.alpha * Coverage(mark, x, y, width, height));
    }
  }
  return huxerui::Bitmap::FromRgba8(width, height, std::move(pixels), 2.0F);
}

} // namespace

huxerui::Bitmap Pigment(Mark mark, huxerui::Color color) {
  // Bitmap equality is storage identity. Reuse immutable marks without retaining an unbounded palette.
  struct Entry {
    Mark mark{};
    huxerui::Color color{};
    huxerui::Bitmap bitmap;
  };
  thread_local std::array<Entry, 48> cache;
  thread_local std::size_t next = 0;
  for (const auto& entry : cache) {
    if (entry.mark == mark && entry.color == color && entry.bitmap.PixelWidth() != 0) {
      return entry.bitmap;
    }
  }
  auto& entry = cache[next];
  entry = {mark, color, Paint(mark, color)};
  next = (next + 1) % cache.size();
  return entry.bitmap;
}

} // namespace ink::detail
