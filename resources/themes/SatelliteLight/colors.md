# SatelliteLight color tokens

Light-mode counterpart of SatelliteDark. Same role structure (surface →
border → text → accent → status), inverted lightness, accent darkened
so it stays legible against white panels.

The QSS file (`style.qss`) is auto-generated from the dark variant by
`scripts/build_light_theme.py`. Don't hand-edit it — change the dark
source (or the mapping in the script) and regenerate.

## Surfaces

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--bg-base`          | `#E8EDF3` | Main window background                    |
| `--bg-surface`       | `#F4F6FA` | Panels, cards, frames                     |
| `--bg-surface-raised`| `#E8EDF3` | Popups, tooltips, hover surfaces          |
| `--bg-plot`          | `#F4F6FA` | Plot canvas (qwt)                         |

## Borders

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--border-subtle`    | `#D3D8E0` | Dividers inside surfaces                  |
| `--border-default`   | `#B5BCC6` | Default control border / hover            |
| `--border-strong`    | `#8C97A8` | Emphasized borders                        |
| `--border-focus`     | `#0E7F92` | Focus ring (== accent)                    |

## Text

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--text-primary`     | `#1A2333` | Default body / control labels             |
| `--text-secondary`   | `#5B6573` | Captions, helper text                     |
| `--text-muted`       | `#97A0AE` | Disabled, placeholders                    |
| `--text-on-accent`   | `#FFFFFF` | Text on primary (accent) buttons          |

## Accent (signal teal)

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--accent`           | `#0E7F92` | Primary buttons, focus, links, plot trace |
| `--accent-hover`     | `#129AB0` | Hover state                               |
| `--accent-pressed`   | `#095969` | Pressed / active state                    |
| `--accent-soft`      | `#CFE7EB` | Selection background, soft highlight      |

## Signal status (reserved meaning)

| Token                | Hex       | Use                                       |
|----------------------|-----------|-------------------------------------------|
| `--status-locked`    | `#1B7A1B` | Carrier locked / acquired / OK            |
| `--status-searching` | `#B26800` | Searching / warning / in-progress         |
| `--status-lost`      | `#C8362E` | Lost / error / critical                   |

## Notes on auto-generation

- The transform preserves dark-side selectors / padding / spacing 1:1.
- `#FFFFFF` is special: in the dark source it usually marked
  text-on-accent, so the mapper keeps it as-is for `background-color`
  rules but rewrites bare `color: #FFFFFF` to the primary-dark token
  (`#1A2333`) — otherwise selected-item / hover text would be invisible
  on a white surface.
- Plot palette (axis / grid / canvas colour) is matched in
  `PlotExtendedStyle::applyTheme(Theme::Light)`; if you change a token
  here, sync that branch too.
