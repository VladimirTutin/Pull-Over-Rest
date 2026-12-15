Pull Over & Rest 0.1.0-beta.1 | Enhanced parking spaces (optional)

Notice
We haven't fully tested how resting and advancing time interact with other
game systems, including missions, random events, and scheduled activities.
Back up your saves before playing.

Requires the Standard plugin and the supported game build. To speed up setup,
the included index lists model IDs and where to find them in levels.rpf.
The generator reads the markings from your game and builds the parking
database on your PC.

1. Install Standard first. Extract the entire Enhanced Generator ZIP to a
   writable folder such as your Desktop. Keep the files together.
2. Install Python 3.11 or newer with Tcl/Tk from python.org/downloads/windows/.
   Select Add Python to PATH if offered. Open a new Command Prompt and run

   python -m pip install numpy scipy

3. In the extracted folder, double-click Generate Parking Database.cmd.
   First, select levels.rpf in your GTA VI game folder.
   Next, select the installed PullOverRest.asi in your ViceHook mods folder.
   The database will be saved beside the plugin you select.
4. Wait for "Saved ... painted bays". Our tests took about a minute and
   found 17,283 bays. The generator creates PullOverRestPaint.bin automatically.
5. If the game is running, press Insert to reload ViceHook plugins or restart
   the game. Otherwise, launch normally. In the driver's seat, press Ctrl+K
   and look for Enhanced at the top. Press Ctrl+K again to hide the overlay.

Still seeing Standard? Check that PullOverRestPaint.bin and PullOverRest.asi
are together in the active ViceHook mods folder, then reload.

For command-line use, run python generate.py "GAME_FOLDER" "MODS_FOLDER"
from this directory. Existing PullOverRestPaint.bin is replaced only on success.
To return to Standard, move PullOverRestPaint.bin out of mods and reload.
Do not share the generated file. Rerun after changing supported builds.
