# SatelliteDark color tokens

A dark, low-fatigue palette tuned for a satellite-tracking workstation.
Operators monitor traces and telemetry for long sessions, so:

- Backgrounds are deep, neutral, slightly blue-shifted — close to a darkened
  oscilloscope/spectrum-analyzer screen.
- Text is warm off-white instead of pure `#FFFFFF` to reduce eye strain.
- The single accent is a saturated cyan — it reads as "signal" and stays
  legible against the dark background without competing with status colors.
- Status colors are reserved for signal/lock state: green = locked,
  amber = searching, red = lost/error. They are never used decoratively.

If you need a new shade, add it here first so the palette stays cohesive.

## Surfaces

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--bg-base`          | `#0A0E14` | Main window background                    |
| `--bg-surface`       | `#13171F` | Panels, cards, frames                     |
| `--bg-surface-raised`| `#1B2230` | Popups, tooltips, menus                   |
| `--bg-plot`          | `#04060A` | Plot canvas (qwt)                         |

## Borders

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--border-subtle`    | `#222936` | Dividers inside surfaces                  |
| `--border-default`   | `#2A3142` | Default control border                    |
| `--border-strong`    | `#3D4658` | Hovered / emphasized borders              |
| `--border-focus`     | `#26C6DA` | Focus ring (== accent)                    |

## Text

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--text-primary`     | `#E6E1CF` | Default body / control labels             |
| `--text-secondary`   | `#A0A4B0` | Captions, helper text                     |
| `--text-muted`       | `#5A6072` | Disabled, placeholders                    |
| `--text-on-accent`   | `#04060A` | Text on primary buttons                   |

## Accent (signal cyan)

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--accent`           | `#26C6DA` | Primary buttons, focus, links, plot trace |
| `--accent-hover`     | `#4DD0E1` | Hover state                               |
| `--accent-pressed`   | `#0097A7` | Pressed / active state                    |
| `--accent-soft`      | `#1E3A5F` | Selection background, soft highlight      |

## Signal status (reserved meaning)

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--status-locked`    | `#66BB6A` | Carrier locked / acquired / OK            |
| `--status-searching` | `#FFB300` | Searching / warning / in-progress         |
| `--status-lost`      | `#EF5350` | Lost / error / critical                   |

## setProperty tags

Use `widget->setProperty("styleTag", "value")` to opt into a variant.
Call `gui::toolkit::theme::ThemeLoader::repolish(widget)` afterwards if the
widget is already shown.

| Property      | Value          | Effect                                    |
|---------------|----------------|-------------------------------------------|
| `styleTag`    | `primary`      | Solid accent fill, dark text              |
| `styleTag`    | `secondary`    | Subtle outlined button (default look)     |
| `styleTag`    | `danger`       | Outlined red button (destructive actions) |
| `styleTag`    | `ghost`        | Borderless flat button (toolbar icons)    |
| `kind`        | `caption`      | Smaller secondary label                   |
| `kind`        | `mono`         | Monospace label (IDs, frequencies, time)  |
| `kind`        | `title`        | Bigger emphasized label                   |
| `signalState` | `locked`       | Green indicator                           |
| `signalState` | `searching`    | Amber indicator                           |
| `signalState` | `lost`         | Red indicator                             |
