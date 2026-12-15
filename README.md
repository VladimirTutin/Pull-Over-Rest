# Pull Over & Rest

Sleep in your car in GTA VI single-player. Park for a quick nap, wait out the night, or wake up in time for an evening job. If your partner is riding with you, you can both rest on the same stop.

<picture>
  <source type="image/avif" srcset="https://raw.githubusercontent.com/VladimirTutin/Pull-Over-Rest/main/docs/gameplay.avif">
  <img src="docs/gameplay.webp" alt="Pull Over &amp; Rest gameplay showing the rest menu and time passing while the car is parked">
</picture>

**[GitHub Releases](https://github.com/VladimirTutin/Pull-Over-Rest/releases)** · [Installation](#installation) · [Controls](#controls) · [Enhanced parking spaces](#enhanced-parking-spaces) · [How detection works](#how-detection-works) · [Troubleshooting](#troubleshooting)

## What happens when you rest

- Choose **1, 4, or 6 hours**, or skip to the next **7 AM** or **9 PM**.
- Hear Jason and Lucia's dialogue and watch the camera pull back for an aerial time-lapse.
- Wake up rested. Your partner shares the recovery if they stay in the same passenger seat. Sleeping doesn't reset hunger.
- Nearby pedestrians and parked cars can change while you sleep. The game decides what repopulates.

## Installation

**Compatibility** — Version 0.1.0-beta.1 targets Windows with Vodka, ViceHook, and GTA VI build `6af783d4`.

> **Notice** — We haven’t fully tested how resting and advancing time interact with other game systems, including missions, random events, and scheduled activities. Back up your saves before playing.

1. Extract **Pull-Over-Rest-0.1.0-beta.1-Standard.zip**. Check [Releases](https://github.com/VladimirTutin/Pull-Over-Rest/releases) for published builds.
2. Copy `PullOverRest.asi` into your ViceHook `mods` folder. Keep the included license notices with the plugin.
3. Reload the plugins or restart the game.

Standard reads the parking rows and dialogue directly from your game. You don't need Python, a separate voice pack, or a first-run scan.

## Controls

Park in an eligible space, stay in the driver's seat, and stop completely for about a second. When **Rest** appears, hold the indicated control for **0.8 seconds**, then release it. Hold your menu choice for **0.4 seconds**.

| Action | Controller (Xbox layout) | Keyboard (default) |
| --- | --- | --- |
| Open Rest | Hold A | Hold E or K |
| Rest 1 hour | D-pad ↓ | ↑ |
| Rest 4 hours | D-pad ← | ↓ |
| Rest 6 hours | Y | ← |
| Morning · 7 AM | X | Space |
| Night · 9 PM | A | E |
| Cancel | B | Ctrl |
| Save or remove a custom resting spot | — | Ctrl+Shift+K |

Release **A** before selecting a duration. If the game displays keyboard keys for the controller layout, follow the on-screen prompts. If choices are hidden, the menu switches to pages with **A** for Next and **B** for Cancel on every page. Outside the menu X keeps its normal game binding. Follow the on-screen prompts if you've changed your bindings. Once you confirm a time, controls lock until the camera returns.

### Custom resting spots

In **Standard** and **Enhanced**, you can save your own resting spots, such as a clearing in the woods.

1. Stop in the driver's seat with the Rest menu closed. Choose dry, reasonably level ground clear of roads and at least 5 metres from mapped parking.
2. Press **Ctrl+K** to open diagnostics. If you see **No mapped bay**, press **Ctrl+Shift+K** once. The mod still checks for roads around the vehicle.
3. Stay still for about a second. **Confirmed parking spot** means the spot is ready. To remove it, return to the spot, wait for that same message, and press **Ctrl+Shift+K** again.

The mod saves your spots in `PullOverRestTurnouts.txt` beside the plugin. Keep this file when updating.

## Standard or Enhanced?

Start with **Standard**. Try **Enhanced** if you often park between painted lines and the Rest prompt doesn't appear.

| | Standard | Enhanced |
| --- | --- | --- |
| Mapped parking | 39,508 spaces across 9,434 rows | Same |
| Live checks for the curb, road and nearby parked cars | Yes | Yes |
| Painted-space detection | No | 17,283 estimated bays on the tested build |
| Setup | Install the plugin | Install Standard and run the generator once |

The two sets overlap. Of the painted bays we measured, **2,455** had centers outside the mapped rows and other confirmed spots. Paint detection estimates spaces from the geometry of the lines. It can miss isolated spaces or mistake other markings for parking.

### Enhanced parking spaces

**[Install Standard](#installation) first.** Enhanced helps the mod recognize painted parking spaces that the game’s map leaves out. Run the generator once per supported game build. It uses a small index to find parking markings in your copy of `levels.rpf`.

1. Download **Pull-Over-Rest-0.1.0-beta.1-Enhanced-Generator.zip** from [Releases](https://github.com/VladimirTutin/Pull-Over-Rest/releases). Right-click the ZIP, choose **Extract All**, and pick a folder such as your Desktop. Keep the extracted files together.
2. Install [Python for Windows](https://www.python.org/downloads/windows/) 3.11 or newer with **Tcl/Tk** support. If the installer offers **Add Python to PATH**, select it.
3. Open a new **Command Prompt** and run this command. Wait for it to finish.

   ```bat
   python -m pip install numpy scipy
   ```

4. In the extracted folder, double-click **Generate Parking Database.cmd**. Two file pickers will open in order.

   | Prompt | File to select |
   | --- | --- |
   | Select levels.rpf | `levels.rpf` in your GTA VI game folder |
   | Select PullOverRest.asi | `PullOverRest.asi` in your ViceHook `mods` folder |

5. Leave the window open until you see **Saved … painted bays**. Our tests took about a minute and found 17,283 bays. The generator saves `PullOverRestPaint.bin` beside the plugin automatically.
6. **If the game is running, press Insert to reload ViceHook plugins** or restart the game. Otherwise, launch it normally. In the driver's seat, press **Ctrl+K** and look for **Enhanced** at the top of the overlay. Press **Ctrl+K** again to hide it.

**Still seeing Standard?** Check that `PullOverRestPaint.bin` and `PullOverRest.asi` are together in the active ViceHook `mods` folder, then reload. If the generator reported an error, check that your game build matches the [supported version](#installation).

To switch back to Standard, move `PullOverRestPaint.bin` out of the mods folder and reload. Keep the generated file local. See the [generator guide](Enhanced/README.txt) for command-line use.

## How detection works

Standard reads the game's parking rows and checks the road around the car. Some painted spaces extend beyond those rows. Enhanced can identify them because the game draws the paint on thin meshes laid over the pavement.

Each mesh is made of triangles. The Enhanced generator groups connected triangles into individual markings, measures their length and width, and calculates where each marking sits in the world. It pairs stripes of similar length, direction, and elevation, then checks for a third stripe at the same spacing. That repeating pattern helps distinguish parking rows from unrelated road markings.

The wireframes show the edges of those triangles. Colors distinguish meshes, and the red circle marks the car’s recorded position.

### Angled spaces

![Overhead wireframe of a street corner with a row of diagonal parking stripes beside the curb.](docs/angled-wireframe.png)

The long diagonal stripes form the sides of each space. The generator measures the gap perpendicular to the stripes to estimate the width of the space. It uses the stripes’ direction to determine which way a parked car should face. Here, two spaces have centers beyond the end of the game's mapped row.

### Parallel spaces

![Overhead wireframe of short parking dividers along a straight curb, with the car center just outside the row.](docs/parallel-wireframe.png)

The short bars along the curb mark the ends of each space. Here, the gap between bars gives the space its length. The generator uses the line connecting their midpoints to determine the direction of parking along the curb. Both spaces nearest the red circle fall outside the game's mapped rows.

When the car stops, the mod checks whether its center falls inside a nearby space and whether it lines up in either direction. It also compares elevations to keep stacked garage floors separate. In this test, the car was between the end bars but too far into the street. Moving it 2.2 m toward the curb put its center inside the space.

## Troubleshooting

**No Rest prompt?** Clear your wanted level and move fully out of traffic. The vehicle needs to be on its wheels, out of water, on reasonably level ground, and away from traffic lights. Bicycles, motorcycles, and scooters are excluded. In a painted bay, center the car and line it up with the space.

**Still unsure why a spot failed?** Press **Ctrl+K** to see the current mode and parking decision. Press it again to hide the overlay.

**Unexpected mode?** Standard means the built-in map rows loaded. If you expected Enhanced, check that the generated file sits beside the loaded plugin. A missing or invalid supplement falls back to Standard. **Live only** means the plugin couldn't find or verify the map data. Check the game build and launch path.

### Reading the parking overlay

These screenshots come from development builds. The version numbers and legend may differ from your release.

Check the top line for the parking decision. Green dots mark the car’s footprint when the spot qualifies. Red marks the road, orange marks grass or dirt, and purple marks a likely sidewalk or curb. Gray dots are other or unidentified surfaces. Grass beside the car is fine. Keep the car itself off the verge.

**Angled parking.** Cyan lines trace the painted spaces. Here the car is still outside the bay, so the top line says **No mapped bay**. Pull between the lines and align the car with the space. The matching lines turn green.

![Cyan dots follow the white lines of an angled space ahead of the car.](docs/angled-parking.png)

**Parallel parking.** **No nearby row** means the map has no parking row here. The mod still recognizes a **Possible parallel bay** beside the traffic lane. The **Rest** prompt in the bottom right confirms you can rest here. Hold the button shown in your game.

![Green dots mark the parked car, red dots mark the traffic lane on the left, and purple dots mark the raised curbside area on the right.](docs/parallel-parking.png)

## Reporting a problem

[Open an issue](https://github.com/VladimirTutin/Pull-Over-Rest/issues) with your mod version, game build, parking mode, and a description of what happened. For a missed space, include a screenshot with **Ctrl+K** enabled and the parking lines visible.

For the source layout, build instructions, and tests, see [BUILDING.md](BUILDING.md).
