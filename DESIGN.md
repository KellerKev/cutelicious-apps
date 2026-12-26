# Cutelicious design guide

Version 0.1. For everyone who makes an app or component for Cutelicious. The rules
come from building real apps; if one gets in the way, change the rule here first.

## Principles

1. **One thing per window.** Say what is going on in one sentence, then show the details.
2. **Calm.** No animation unless something is happening. Colour only where it means something.
3. **Light on old hardware.** 4 GB of RAM and weak graphics are the target: no blur, no
   background work, nothing animated while hidden.
4. **Follow the user.** Their font, their language, and light or dark mode, which
   changes while the app is open.

## Colours

Use the names from `Cutelicious.Ui.Theme`, never a colour value in an app.

| Name | Light | Dark | For |
| --- | --- | --- | --- |
| `window` | `#f5f6f7` | `#383c4a` | Window background, same as the title bar |
| `surface` | `#ffffff` | `#404552` | Lists and cards |
| `border` | `#dcdce2` | `#505666` | Edges and dividers |
| `hover` | `#ececf0` | `#4a5060` | Pointer over a control |
| `pressed` | `#dedee4` | `#555c6e` | Control held down |
| `text` | `#333333` | `#e6e9ef` | Text |
| `subtleText` | `#63636d` | `#b4bbc8` | Descriptions and versions |
| `accent` | `#3689e6` | `#3689e6` | Keyboard focus, activity; never behind text |
| `accentFill` | `#2873c9` | `#2a70c4` | Primary button |

Text has a contrast of at least 4.5:1, which the tests check. Colour never carries
meaning alone: add a word or an icon.

## Space and shape

- Spacing is 6, 12 or 24 (`spaceS`, `space`, `spaceL`). Window margin: 24.
- Corners: 6 for buttons, 10 for cards, the same as window corners.
- Controls are 34 high. Windows work from 480 x 400 upwards.

## Text

- The user's font. Titles are 1.6 times its size, small text 0.9 times. No other sizes.
- Weights: DemiBold for titles and section headings, Medium for names and buttons.
- Long text is shortened with "…" in lists and wrapped everywhere else.

## Components

- **Button.** At most one `primary` per window: what most people want to do next.
- **List.** One card, divided into sections with a heading, most urgent section first.
- **Main actions** sit at the bottom right of the window, the primary one last.
- **Message page.** Icon, title, one sentence, one button. For empty, done and failed.
- **NavItem.** One line of a sidebar, for up to about a dozen groups.
- **TextField.** For search, at the top of what it searches. Results appear while typing.
- **BusyDots.** For waiting without a known end. Say what is being waited for.
- **ProgressBar.** For waiting with a known end. Each step says its name and starts at 0.
- **Question page.** A message page with two buttons, the one that goes on being `primary`
  and named after what it does: "Remove and install", never "OK" or "Yes". Ask only
  before something is lost, and show everything that would be.

Every screen has all its states designed: busy, empty, full and failed.

## Icons

Original drawings only, no logos or lookalikes from other systems. Status icons are a
filled circle with a white sign: green for done, blue for information, orange-red for failed.

## Words

- Plain and short: "Everything is up to date", not "No updates were found by the system".
- Sentence case. Buttons start with a verb: "Try again".
- Errors say what the user can do; the technical reason goes below in small text.
- Everything is translatable, with numbers and sizes in the user's format.

## Keyboard and screen readers

Everything works without a mouse, focus is always visible, and controls have an
accessible name.

## Building apps

- C++20, Qt 6.8 or newer, QML, CMake. Apache 2.0.
- Logic in C++, looks in QML. QML asks the model what to show and decides nothing itself.
- Data comes through a small interface, so every app has a `--demo` mode and tests that
  need neither network nor root.
- Apps never run as root. System services such as PackageKit do that part.
- A component moves into `Cutelicious.Ui` when a second place needs it.
