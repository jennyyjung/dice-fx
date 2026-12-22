# Dice FX

A playful reverse delay for Ableton Live: load it, pick a preset, turn the die.

**Status:** the reverse delay works. The ten presets are random placeholders that still need tuning by ear.

- [What makes up a reverse delay](docs/REVERSE_DELAY.md)
- [Spec](docs/SPEC.md)
- [Build plan](docs/BUILD_PLAN.md)
- [Safety review](docs/SAFETY_REVIEW.md)
- [How to install](#how-to-install)

## How to install

You need Ableton Live and the file `DiceFX-Windows.zip`. The repo is private, so either ask bisu for the zip, or, if you have access, open the newest green run under [Actions](https://github.com/jennyyjung/dice-fx/actions) and download the **DiceFX-Windows** artifact.

Close Live before you start, then pick one way.

### Windows: by hand

1. Right-click the zip and choose **Extract All**.
2. Copy the whole `Dice FX.vst3` folder into `C:\Program Files\Common Files\VST3`. Choose **Continue** when Windows asks for permission.
3. [Turn it on in Live](#turn-it-on-in-live).

### Windows: copy-paste commands

Right-click the Start button, open **Terminal (Admin)**, and paste this. It expects the zip in your Downloads folder.

```powershell
$zip = "$HOME\Downloads\DiceFX-Windows.zip"
$unpacked = "$env:TEMP\DiceFX"
$vst3 = "C:\Program Files\Common Files\VST3"

Unblock-File $zip -ErrorAction Stop
Expand-Archive $zip $unpacked -Force -ErrorAction Stop
New-Item $vst3 -ItemType Directory -Force | Out-Null
Copy-Item "$unpacked\Dice FX.vst3" $vst3 -Recurse -Force -ErrorAction Stop
Get-Item "$vst3\Dice FX.vst3"
```

The last line shows the installed folder. Then [turn it on in Live](#turn-it-on-in-live).

### Copy-paste prompt for an AI assistant

Paste this into an assistant that can run commands on your computer, such as Claude Code:

```text
Install the Dice FX audio plugin on this Windows PC for Ableton Live.

1. Find DiceFX-Windows.zip in my Downloads folder. If it isn't there, ask me where it is. Don't download it from anywhere else.
2. Check that Ableton Live is closed. If it's open, ask me to save and close it. Don't close it yourself.
3. Unblock the zip and extract it to a temporary folder.
4. Copy the whole "Dice FX.vst3" folder into C:\Program Files\Common Files\VST3, replacing an older Dice FX if there is one. This needs administrator rights, so ask me to approve it.
5. Confirm that "Dice FX.vst3" is in that folder and contains Contents\x86_64-win\Dice FX.vst3.
6. Don't change or delete any other plugin.

Then tell me how to finish in Live: Settings > Plug-Ins, turn on "Use VST3 Plug-In System Folders", press Rescan, and drag Dice FX onto an audio track.
```

### Mac: build it yourself

There is no ready-made Mac build yet. You need access to this repo, Xcode and [CMake](https://cmake.org/download/). Paste this into Terminal:

```bash
git clone https://github.com/jennyyjung/dice-fx.git
cd dice-fx
cmake -S . -B build -DDICEFX_BUILD_TESTS=OFF
cmake --build build --config Release --parallel
mkdir -p ~/Library/Audio/Plug-Ins/VST3
cp -R "build/DiceFX_artefacts/Release/VST3/Dice FX.vst3" ~/Library/Audio/Plug-Ins/VST3/
```

### Turn it on in Live

1. Open Live and go to **Settings > Plug-Ins**.
2. Turn on **Use VST3 Plug-In System Folders**, then press **Rescan**.
3. Find **Dice FX** under **Plug-Ins** in the browser and drag it onto an audio track.

**Not showing up?** Check that `Dice FX.vst3` sits directly inside the `VST3` folder, not inside another folder, then rescan.

## Build from source

Needs CMake 3.22 or later and a C++20 compiler. CMake downloads JUCE and Catch2.

```
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The VST3 and the Standalone test player end up in `build/DiceFX_artefacts/Release`.

GitHub Actions builds, tests and validates a Windows version on every push. Download it from the run's **DiceFX-Windows** artifact.

Never enable fast-math: it removes the NaN checks that protect the output.
