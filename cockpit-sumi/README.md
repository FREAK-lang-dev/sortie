# cockpit-sumi

Fly [cockpit](https://hangar.freaklang.dev/units/cockpit) with sumi ink. cockpit
records every frame in its black box; cockpit-sumi paints that box with
[sumi](../sumi) (antialiased Inter text, smooth circles and lines) and shows it
with `ui::draw_pixels`, one band at a time. Frames that did not change are not
painted again.

Needs a FREAK with `ui::draw_pixels` (Freak-lang PR #411).

See `examples/hello`.
