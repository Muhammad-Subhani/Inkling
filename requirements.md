# Inkling: UI Redesign Requirements

## 0. Read this first

The core of Inkling (drawing, selection, hit testing, transforms, history) is finished and working. This task is **visual only**. The goal is to make the app look exactly like the reference screenshot, `reference.png` (put it in `docs/reference.png`; it is the source of truth for every visual decision).

### Hard rules

1. **Work on a new branch.** Create `ui/redesign` from the current main branch before touching anything. Commit in small steps (one commit per section below) so any step can be reverted.
2. **Do not change core logic.** Do not modify hit testing, selection, marquee logic, transforms, coordinate math, history, or tool behaviour.
3. **Hit areas must not shrink or move.** If a handle, edge, or marquee gets a nicer look, the area that responds to the mouse must stay identical to what it is today. If hit-testing code reads a visual constant (handle size, padding, stroke width), keep that constant as is and draw the new visual separately.
4. **Verify after every visual change** using the checklist in section 9. A pretty UI that breaks selection is a failed task.
5. **Out of scope for now** (these are the next job, do not build them):
   - The colour palettes (Border colours, Body colours)
   - The bottom property bar (Rectangle label, Border, Body, Width, Text size, layer/duplicate/lock/delete buttons)

   Everything else in the reference is in scope.

---

## 1. Fonts

Font files are already in the project at `assets/Fonts/` (folders `Caveat`, `Inter`, `Roboto`). The current screenshot shows a monospace/pixel fallback font everywhere, which means no font is loaded yet.

| Use | Font | Weights |
|---|---|---|
| All UI text: the hint at the top, labels, the zoom percentage, the "Untitled board" label, tooltips and shortcut letters | **Inter** | 400, 500, 600 |
| Logo / heading ("Inkling") | **Inter** SemiBold (600) | 600 |
| Text **on the canvas** (text inside shapes, standalone text objects such as "draw anything") | **Caveat** | 400 (Bold 700 if present) |

- Load them with `@font-face` pointing at the local files (prefer `.woff2`; fall back to `.ttf`). Use `font-display: swap`.
- Roboto is not used by the design. Do not apply it anywhere.
- **Canvas text must use Caveat too.** If text is drawn with canvas `ctx.font` (or SVG text), make sure the font is fully loaded before the first render (`document.fonts.load('24px Caveat')` and `document.fonts.ready`), then redraw. Otherwise the canvas silently uses a fallback font.
- Any text measurement used for sizing text boxes must use the same font as rendering. If switching to Caveat changes measured widths, make sure the text box and its hit area still match the rendered text.

---

## 2. Global look

- App background: very dark, near-black (about `#111113`). Sample exact values from `reference.png`.
- The infinite plane has a **subtle dot grid**. Dots are small, low contrast, evenly spaced, and they must **pan and zoom with the canvas** (they are part of the world, not a fixed overlay). Keep the dots from becoming noise at low zoom: fade or increase the spacing when zoomed far out.
- Floating panels (logo, toolbar, minimap, undo/redo, zoom) share one style: dark surface slightly lighter than the background (about `#1a1a1f`), 1px subtle border, rounded corners (about 12 to 14px), soft shadow. Use CSS variables or design tokens so the bottom bar can reuse them later.
- Accent colour is a soft purple/indigo (the active tool background and the selection outline). Sample it from the reference.

---

## 3. Top-left: logo panel

Exactly as in the reference:

- A pill/panel containing a **pencil icon** (outline style, purple), then the word **Inkling** in Inter SemiBold, then a thin separator, then a smaller, muted **"Untitled board"** label.
- The current build only shows the logo with no board label. Add "Untitled board" as a static label (do not build renaming or board logic).
- The logo must match the reference in icon, weight, size, spacing, and colours.

## 4. Top-centre: hint text

- Small muted text centred at the top: **"Hold Space and drag to pan · scroll to zoom"**.
- "Space" is slightly brighter/heavier than the rest, as in the reference.
- Inter, no background, not interactive (`pointer-events: none`) so it never blocks the canvas.

## 5. Left toolbar

- Vertical floating panel, vertically centred on the left, matching the reference spacing, size, and corner radius.
- Tools in order, with the shortcut letter shown small at the bottom-right of each button, as in the reference: Hand (H), Select (V), a small divider, Rectangle (R), Diamond (D), Ellipse (O), Arrow (A), Line (L), Pencil (P), Text (T), Eraser (E).
- The current build also has a magic-wand tool (K). **Keep it**; it is a real feature. Style its icon to match the others and place it where it currently is relative to Text and Eraser.
- Match the reference icon style: thin consistent stroke, same size, same colour. The current icons are inconsistent (some filled, some outlined, a different Text icon, a different Line icon). The Line tool icon is a diagonal line, and the Text tool icon is a serif "T", as in the reference.
- Active tool: rounded square with a purple/indigo background and a light icon. Hover state: a subtle lighter background.
- Do not change which keys activate which tool.

## 6. Bottom-left (undo/redo) and bottom-right (zoom)

- Undo/redo: small floating panel with two circular-arrow icon buttons, bottom-left, as in the reference. Disabled state is dimmed (redo is dim in the reference). Behaviour is unchanged.
- Zoom: floating panel bottom-right with `−`, the percentage (e.g. `100%`), and `+`, as in the reference. Behaviour is unchanged.
- (The bottom-centre property bar is **not** part of this task. Leave a clear empty area for it, and do not place anything where it will go.)

## 7. Minimap (top-right)

Match the reference panel: same size, position, corner radius, border, and background. Inside it:

- A **viewport indicator**: a purple outlined rectangle showing what part of the world is visible, with a slightly translucent fill, as in the reference.
- Each canvas object is drawn in the minimap as a **miniature of its real shape**. Currently everything is a plain rectangle, which is wrong. New rules:

| Canvas object | Minimap rendering |
|---|---|
| Rectangle | Filled rounded rectangle |
| Diamond | Filled diamond |
| Ellipse / circle | Filled ellipse (a circle stays a circle) |
| Arrow | A **thick line** following the arrow's path (straight segment from start to end is enough; no arrowhead needed) |
| Line | A thick line |
| Text | A filled box matching the text's bounding box |
| Freehand (pencil) stroke | Thin polyline of the stroke, simplified or downsampled |

- **Rotation must be respected.** A rotated rectangle, diamond, ellipse, or text box appears rotated in the minimap by the same angle around the same centre.
- Fill is a muted grey-blue (as in the reference). Shapes are drawn simply, with no text and no fine detail.
- Minimap scale: it fits all content plus the viewport with some padding (as it does today). Only the drawing changes. If the minimap supports click or drag to navigate, that must work exactly as before.
- The minimap must stay performant with many objects (do not redraw on every mouse move if nothing changed).

---

## 8. Canvas objects (the infinite plane)

The infinite plane must look exactly like the reference. Study these items and match them:

- **Shapes** (rectangle, diamond, ellipse): rounded corners on rectangles, 2px-ish borders, subtle dark body fill, crisp anti-aliased edges. Colours come from existing shape properties, so do not redesign the palette (that is the next job). Only match geometry, stroke thickness, and corner radii.
- **Text inside shapes and standalone text**: Caveat, centred in the shape, as in the reference ("file one", "idea", "sync", "draw anything").
- **Arrows**: open (V-shaped) arrowheads, smooth stroke, solid or dashed (the reference has a dashed one), round line caps and joins.
- **Pencil strokes**: smooth, round caps and joins (like the yellow wave in the reference).
- **Selection**:
  - Thin purple outline around the selected object (rotated with it).
  - Small square resize handles at the corners (white/dark fill with a purple border).
  - A **rotation handle**: a small circle on a short stem above the top edge, as in the reference.
  - Visual size of handles may be tuned to match the reference, but the **hit areas must remain what they are now**.
- **Selection marquee** (drag-select box): subtle translucent purple fill with a thin purple border. Restyling only.
- Nothing visual may change the world-space geometry used for hit testing (bounds, rotation, padding). If a visual needs extra padding (for example a glow), draw it outside the hit-test path.

---

## 9. Verification checklist (do this after every section)

Test all of this manually and confirm nothing changed in behaviour:

- [ ] Click to select a rectangle, diamond, ellipse, arrow, line, pencil stroke, text. Selection works at the same places as before (edges, fills, near-miss tolerance).
- [ ] Marquee drag-select picks the same objects as before, including partially overlapping and rotated ones.
- [ ] Resize handles: all corners and edges still grab and resize correctly.
- [ ] Rotation handle still grabs and rotates. Hit-test of rotated shapes still correct after rotating.
- [ ] Eraser removes the same objects as before.
- [ ] Text: create, edit, and select text; the box matches the rendered Caveat text.
- [ ] Pan (Space+drag, Hand tool) and zoom (scroll, zoom buttons) work. Hit-testing stays accurate at zoom levels like 50%, 100%, and 200%.
- [ ] Every tool key works (H V R D O A L P T K E).
- [ ] Undo/redo work.
- [ ] Minimap: viewport rectangle tracks pan/zoom, and each object type renders as its correct miniature, rotated correctly.
- [ ] No console errors. No fallback fonts visible anywhere.

## 10. Definition of done

- Side by side with `reference.png`, the logo panel, hint, toolbar, undo/redo, zoom, minimap, dot grid, shapes, text, arrows, strokes, and selection visuals match.
- Only the colour palettes and the bottom property bar are visibly missing (next job).
- Hit-testing and selection behave identically to the pre-redesign branch.
- Work is committed on `ui/redesign`, ready for review. **Do not merge it into main.**
