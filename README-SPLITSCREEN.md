# Extreme Tux Racer — 2-Player Horizontal Split-Screen (SteamOS Edition)

A native 2-player horizontal split-screen fork of **Extreme Tux Racer 0.8.4** designed for **SteamOS** with **two Xbox controllers**.

## What's New
- **Horizontal Split-Screen (Top / Bottom):** Player 1 races in the top viewport, Player 2 in the bottom viewport, with independent cameras, view frustums, snow effects, and compact per-player HUDs + live `1ST`/`2ND` indicator and dual progress bar.
- **Both Players Physically Exist on the Slope:** Both penguins start side-by-side, see each other in both views, carve independent snow tracks, compete for **shared herrings**, and physically **bump/collide** with each other.
- **Dual Xbox Controller Support (Menus + Racing):** Plug-and-play support for two Xbox controllers (including hot-plugging), plus full Xbox controller menu navigation so no keyboard/mouse is needed in SteamOS Gaming Mode.
- **Character Switching & Instant Rematch:** Pick separate characters for P1 and P2 right on the course select screen (`X` for P1, `Y` for P2), and press `Y` on the head-to-head results screen for an instant rematch.
- **Gentle Christmas Carol Soundtrack:** All 10 music tracks replaced with open-licensed (CC-BY) studio instrumental Christmas carol arrangements by Kevin MacLeod (*Silent Night*, *Jingle Bells (Calm)*, *Angels We Have Heard On High*, *Deck the Halls*, *Dance of the Sugar Plum Fairies*, *Oh Holy Night*, *It Came Upon a Midnight Clear*, *Oh, Little Town of Bethlehem*, and *We Wish You a Merry Christmas*).
- **Modern Alpine Holiday UI & Vector HUD:** Full-screen twilight alpine pine-valley menu artwork, custom snow-capped chrome-and-gold holiday title emblem, frosted-glass console button pills, bottom Xbox controller prompt bar, and a crisp vector-drawn split-screen HUD.
- **Real 3D World Models (Replacing 2D Sprites):** Every flat crossed-quad tree, shrub, herring, slalom flag, and start/finish banner has been replaced with GPU-compiled stylized low-poly 3D OpenGL models—snow-capped alpine pines with warm fairy lights, decorated Christmas trees with ornaments & golden stars, snowy holly shrubs, spinning 3D metallic-gold herrings, candy-cane slalom flags, and 3D alpine start/finish archways.

---

## Controls

### Xbox Controllers (P1 = Controller 1, P2 = Controller 2)

| Action | Menus | In Race |
|---|---|---|
| **Navigate / Steer** | Left Stick / D-Pad | Left Stick X / D-Pad Left-Right |
| **Select / Paddle (Boost)** | `A` or `Start` | `A`, Left Stick Up, or `RT` |
| **Back / Brake** | `B` | `B`, Left Stick Down, or `LT` |
| **Charge & Jump** | — | Hold `X` or `RB`, release to jump |
| **Tricks (in air)** | — | Hold `Y` or `LB` + Stick direction |
| **Cycle Characters (Course Select)** | `X` (P1) / `Y` (P2) | — |
| **Reset Player on Track** | — | `View / Back` (resets only that player) |
| **Cycle Camera View** | — | `L3` or `R3` (independent per player) |
| **Pause** | — | `Menu / Start` |
| **Instant Rematch (Results)** | `Y` | — |

### Keyboard Fallback (2-Player Testing)
- **Player 1:** `W A S D` (paddle/steer/brake), `Space` (jump), `LShift`/`T` (trick), `R` (reset), `1/2/3` (camera)
- **Player 2:** `Arrow Keys`, `RCtrl`/`Enter` (jump), `RShift` (trick), `Backspace` (reset), `7/8/9` (camera)

---

## How to Build & Download onto SteamOS

1. **Push this folder to a new GitHub repository** (e.g. `extreme-tux-racer-splitscreen`).
2. **GitHub Actions automatically builds the SteamOS AppImage** (`.github/workflows/build-steamos.yml`):
   - Open your repo's **Actions** tab → click the latest **Build SteamOS AppImage** run → download **`ExtremeTuxRacer-SplitScreen-SteamOS`** (unzip to get `ExtremeTuxRacer-SplitScreen-x86_64.AppImage`).
   - Or push a version tag (`git tag v1.0.0 && git push --tags`) to publish a direct download under **Releases**.
3. **Install on SteamOS:**
   - Switch to **Desktop Mode** on SteamOS and download `ExtremeTuxRacer-SplitScreen-x86_64.AppImage`.
   - Right-click the `.AppImage` → **Properties** → **Permissions** → check **Is Executable**.
   - Right-click the `.AppImage` → **Add to Steam**.
   - Switch back to **Gaming Mode**, connect both Xbox controllers, and launch **Extreme Tux Racer**!
   - Pick **2P Split-Screen** on the main menu (selected by default—just press `A`!).
