#pragma once

#include <huxerui/bitmap.h>
#include <huxerui/color.h>

namespace ink::detail {

enum class Mark { Stroke, Wash, Outline, Field, Square, Check, Ring, Drop, Track, Line, Sweep, Paper };

huxerui::Bitmap Pigment(Mark mark, huxerui::Color color);

} // namespace ink::detail
