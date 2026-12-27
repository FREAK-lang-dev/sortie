# sumi

Ink for pixels: an antialiased 2D painter in pure FREAK. Rounded rects,
strokes, shadows, gradients, fine lines and arcs, and baked text (Inter and
JetBrains Mono). It paints in horizontal bands, so a full window never needs
a whole-frame coverage buffer. It paints the Mado browser and the Sortie IDE.

No C, no bindings; builds on FREAK 0.16.0 or newer.

```toml
[dependencies]
sumi = "^0.1.0"
```

## Paint a frame

```freak
use sumi::{sumi_begin, sumi_rect, sumi_stroke, sumi_shadow, sumi_text, sumi_render_rgba}

task main() {
    sumi_begin(320, 120, 16316664)                       -- width, height, background 0xRRGGBB
    sumi_shadow(20, 20, 280, 80, 10, 12, 0, 60)          -- x, y, w, h, radius, blur, colour, alpha
    sumi_rect(20, 20, 280, 80, 10, 16777215, 255)        -- x, y, w, h, radius, colour, alpha
    sumi_stroke(20, 20, 280, 80, 10, 1, 14540253, 255)   -- ..., line width, colour, alpha
    sumi_text(40, 66, "hello, ink", 20, 1, 2236962, 255) -- x, baseline, text, size, weight, colour, alpha
    pilot rgba = sumi_render_rgba()                      -- ByteBuffer, 4 bytes per pixel
}
```

Commands are recorded first and painted when you ask for pixels:
`sumi_render_rgba()` gives the whole frame, `sumi_paint_band` /
`sumi_band_append_rgba` paint one band at a time (`sumi_set_band(rows)` sets
the band height).

## Text

Weights: 0 Inter regular, 1 Inter bold, 2 Inter medium, 3 JetBrains Mono,
4 JetBrains Mono bold. Inter is baked at the common UI sizes and the nearest
one is used; Mono is baked at 12, 13, 14, 16 and 18. Measure with
`sumi_text_width`, `sumi_text_width_snapped`, `sumi_glyph_advance`, `sumi_ascent` and `sumi_descent`.
Box-drawing characters fall back to matching rules.

## Repaint only what changed

`sumi_plan(force)` compares this frame's commands with the last planned one
and works out the rows that need painting plus spans that only scrolled
(`sumi_scroll_layer` marks a scrolling area). Read the plan with
`sumi_plan_rows`, `sumi_plan_x/y/w/h`, `sumi_plan_dy`, `sumi_plan_start/end`
and `sumi_plan_spans`, move the scrolled pixels yourself, and paint only the
damaged rows.
