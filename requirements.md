# Inkling: Property Bar Restyle + Colour-Click Bug Fix

**Audience:** the coding agent (agy). Read this whole file before touching any code.

## 0. Ground rules (most important)

1. **Create a new branch first.** From the current working branch, run:
   ```
   git checkout -b fix/property-bar-style
   ```
   Do all work on this branch. Never commit to `main` or `ui/redesign`.
2. **Do not change anything outside the scope below.** No refactors, no renames, no reformatting of unrelated files, no "while I'm here" improvements, no dependency changes, no Makefile changes.
3. **Do not break existing behaviour.** Selection, marquee, hit testing, move/resize/rotate, tools, pan/zoom, minimap, undo/redo, save/load (JSON) must all work exactly as they do now.
4. **Only touch the bottom property bar** (drawing/layout code, colour constants it uses) and the one input bug described in section 3.
5. If something in this file is ambiguous, choose the smallest possible change. Do not invent features.
6. Commit in small steps with clear messages (one commit for the restyle, one for the bug fix).

## 1. Reference

The reference image is `refrence.png` (the Inkling screenshot with a selected rotated rectangle "file one" and the bottom bar showing `Rectangle | Border | Body | Width | Text size | icons`). The current implementation screenshot shows a bar that is functionally similar but looks different. **Make the bar look like the reference.**

## 2. Task A: Restyle the bottom property bar to match the reference

### 2.1 Keep my widgets, do NOT add new ones

The reference bar contains extra buttons that I have **not** implemented and do **not** want added in this task:

- Layers / stack icon
- Copy / duplicate icon
- Lock icon

**Do not add these.** Keep only the widgets I already have (shape label chip, Border colours, Body colours, Width, delete/trash, and any others currently in my bar). Where the reference shows a `Text size` group (A- / 24 / A+), only keep it if it already exists in my bar; do not add it if it is missing.

The delete (trash) button stays, styled like the reference (muted red icon).

### 2.2 Visual spec (sampled from the reference screenshot, 1600x1000)

Match these as closely as possible. All values are exact samples from the reference.

**Surfaces**

| Element | Colour |
|---|---|
| Canvas background | `#121214` |
| Bar / toolbar / panel background | `#1B1A1F` |
| Label chip background ("Rectangle") | `#26262F` |
| Dividers between groups | `#222126` (1 px, subtle, vertical) |
| Selected / active item (width button, active tool) | `#3B386F` |

**Border colour palette (6 swatches, in this exact order)**

| # | Name | Hex |
|---|---|---|
| 1 | white / light grey | `#E6E5EA` |
| 2 | red | `#FD8B8C` |
| 3 | green | `#7EE1A0` |
| 4 | blue | `#7DB7FF` |
| 5 | purple | `#A4A0FE` |
| 6 | yellow | `#FFD478` |

**Body (fill) colour palette (4 swatches, in this exact order)**

| # | Name | Value |
|---|---|---|
| 1 | none / transparent | Dark circle with a diagonal red slash (red approx. `#FA9196`) |
| 2 | dark indigo | `#33325C` |
| 3 | dark blue | `#25374F` |
| 4 | dark green | `#25402F` |

> The palettes must be **exactly** these colours and in this order. Do not "improve" or adjust them. The same colour values should be used when a swatch is applied to a shape, so the shape's border/body shows the same colour as the swatch.

**Swatch style**

- Perfectly circular swatches, about 24 px diameter, about 9 px gap between them (in the 1600x1000 reference).
- The **currently selected** swatch has a clear light ring (about 2 px, near white) separated from the fill by a thin gap. Unselected swatches have no ring.
- Swatches are vertically centred in the bar.

**Bar container**

- Floating, horizontally centred at the bottom of the window, with a margin of roughly 25 px from the bottom edge.
- Rounded corners (approx. 12 to 14 px radius), background `#1B1A1F`, with a very subtle 1 px border slightly lighter than the background and a soft shadow if the renderer supports it.
- Height about 65 px, with comfortable horizontal padding (about 16 px) and equal spacing between groups, separated by the subtle vertical dividers.

**Group labels**

- Small muted labels ("Border", "Body", "Width") sitting **above** their controls, about 11 to 12 px, Inter font, muted grey (about `#8A8A93`).
- The shape-name chip ("Rectangle") on the far left: small icon + text in Inter, about 14 px, light colour (about `#E6E5EA`), inside a rounded chip with background `#26262F`.

**Width control**

- Three buttons showing a thin, medium and thick horizontal line.
- The selected one has a rounded-rectangle highlight in `#3B386F`; the line inside is white/light.

**Delete button**

- Trash icon in a muted red (about `#E4676B`), no background until hovered (subtle hover state).

**Fonts**

- Use **Inter** from `assets/Fonts` for all bar text (already in the project). Do not load any other font.

### 2.3 Behaviour must stay the same

Only the look changes. The same swatch/width/delete buttons must do exactly what they do now when clicked. Do not change what any control does, only how it looks.

## 3. Task B: Fix the "shape drifts below the bottom bar when I click a colour" bug

### Symptom

With a shape selected, clicking a colour swatch in the bottom bar changes the colour, but **the selected shape also jumps/drifts to the position where I clicked** (which is below/behind the bottom bar). It should stay exactly where it is.

### Likely cause (verify before changing)

The click on the bar is not being consumed by the UI, so the same mouse press/drag **also reaches the canvas input logic**, which treats it as a move/drag on the selected shape (the shape follows the mouse or snaps to the click position).

### Required fix

1. Find where mouse input is processed for the canvas (selection / drag / resize / rotate handling).
2. Before any canvas interaction starts, check whether the mouse is over the property bar (and, for consistency, any other UI panel I already have, but only if the same bug exists there). If it is, **the canvas must ignore that press entirely**: it must not start a drag, must not change selection, must not deselect, and must not move or resize anything.
3. Make sure a drag that **starts on the canvas** is unaffected, and that a press that **starts on the bar** never turns into a canvas drag even if the mouse moves while held.
4. After the fix, clicking any Border/Body swatch, Width button, or the delete button must leave the shape's position, size and rotation completely unchanged (delete obviously removes it).
5. The bar's hit-test rectangle must match the bar's drawn rectangle (including after the restyle, since sizes change). If the bar size is computed in one place, reuse that same value for hit-testing instead of duplicating numbers.

## 4. Acceptance checklist

- [ ] Work is on branch `fix/property-bar-style`, nothing committed to other branches.
- [ ] Project still builds and runs with `make run` with no new warnings or errors.
- [ ] Bar visually matches the reference (colours, swatch style, labels, spacing, rounded container, dividers), using Inter.
- [ ] Border palette: 6 swatches, exact hex values and order from section 2.2.
- [ ] Body palette: 4 swatches (none/transparent with red slash, then 3 dark fills), exact values and order.
- [ ] The swatch actually applied to a shape uses the same colour as shown on the swatch.
- [ ] No lock, copy or layers buttons were added.
- [ ] Clicking any swatch or width button does **not** move, resize or rotate the selected shape.
- [ ] Clicking on empty canvas still deselects; dragging shapes, marquee, resize handles, rotation handle still work as before.
- [ ] Pan, zoom, minimap, undo/redo, save/load unchanged.
- [ ] `git diff main --stat` shows changes only in the files related to the property bar and the input handling.

## 5. Report back

When done, reply with:
1. The list of files changed, each with a one-line reason.
2. The root cause of the drifting bug in your own words.
3. Anything you noticed but deliberately did **not** change.
