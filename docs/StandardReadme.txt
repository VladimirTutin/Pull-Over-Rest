Pull Over & Rest 0.1.0-beta.1 | Standard

Notice
We haven't fully tested how resting and advancing time interact with other
game systems, including missions, random events, and scheduled activities.
Back up your saves before playing.

For the tested Vodka / ViceHook setup and GTA VI build 6af783d4.
Copy PullOverRest.asi into the ViceHook mods folder and retain the license notices.
Reload plugins or restart the game. No Python, scan or audio files are needed.
The plugin reads parking rows and dialogue directly from your game.
Park in an eligible spot, stop for one second, and hold A on a controller or E/K on keyboard.
Hold A for 0.8 seconds to open the native Rest menu.
Release A before selecting. Hold each choice for 0.4 seconds.
D-pad down for 1 hour, left for 4 hours, A for 6 hours, X for Morning, Y for Night, B to cancel.
If choices are hidden, use A for Next and B to cancel on every page.
Ctrl+K shows diagnostics. Standard includes the mapped rows and live checks.

Custom resting spots (Standard and Enhanced)
Stop in the driver's seat with the Rest menu closed. Choose dry, reasonably
level ground clear of roads and at least 5 metres from mapped parking.
If Ctrl+K shows "No mapped bay", press Ctrl+Shift+K once to save the spot.
The mod still checks for roads around the vehicle. Stay still for about a
second and look for "Confirmed parking spot". To remove a saved spot, return
to it, wait for that message and press Ctrl+Shift+K again.
Your saved spots are in PullOverRestTurnouts.txt beside the plugin.
Keep this file when updating.

To detect additional painted parking spaces, download the Enhanced Generator ZIP from
https://github.com/VladimirTutin/Pull-Over-Rest/releases and follow its README.txt.
It creates PullOverRestPaint.bin beside the installed PullOverRest.asi.
Press Insert to reload or restart the game, then check for Enhanced with Ctrl+K.
Live only means the map archive could not be located or verified.
Developer shortcuts are off by default.
