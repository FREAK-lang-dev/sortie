# cockpit-sumi

Fly [cockpit](https://hangar.freaklang.dev/units/cockpit) with sumi ink. cockpit
records every frame in its black box; cockpit-sumi paints that box with
[sumi](../sumi) (antialiased Inter text, smooth circles and lines) and shows it
with `ui::draw_pixels`, one band at a time. Frames that did not change are not
painted again.

Needs a FREAK with `ui::draw_pixels` (Freak-lang PR #411).

See `examples/hello`.

## Pictures

Sumi has no image op. To show decoded pixels (a photo, an icon), end the
frame with `sumi_over_picture(x, y, w, h, rgba, clip_x, clip_y, clip_w,
clip_h, generation, show)` instead of `sumi_over()`: the RGBA buffer (alpha
already blended) is laid over the painted frame and cut to the clip
rectangle. Bump `generation` when the pixels change. The picture is drawn
again only when it changed, moved, or sumi painted rows under it, and the
frame is painted whole once when it goes away. Nothing sumi draws can cover
it, so pass `show = false` while a menu or popup would overlap it.
