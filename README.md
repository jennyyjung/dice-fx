# RevRev

A playful reverse delay for Ableton Live: load it, pick a preset, raise a paw.

It was called Dice FX until version 0.5.

**Status:** the reverse delay works, with a rhythm pattern for every module and an on/off switch for every module but Dry/Wet. Drag the modules to [change the order](docs/SPEC.md#moving-modules) of the effects. You can also drop a sound in and drag its [reverse reverb](docs/SPEC.md#bounce-a-reverse-reverb) out as an audio file. A new one starts at Init, which leaves the track untouched until you raise Dry/Wet. It has ten more factory presets: Halo and Undertow, approved by ear, and eight placeholders in their style.

- [What makes up a reverse delay](docs/REVERSE_DELAY.md)
- [Spec](docs/SPEC.md)
- [Build plan](docs/BUILD_PLAN.md)
- [Test sheet](docs/TESTING.md)
- [Safety review](docs/SAFETY_REVIEW.md)
- [How to install](#how-to-install)

## How to install

You need Ableton Live and the file `RevRev-Windows.zip`. The repo is private, so either ask bisu for the zip, or, if you have access, open the newest green run under [Actions](https://github.com/jennyyjung/dice-fx/actions) and download the **RevRev-Windows** artifact. Don't use **Code > Download ZIP**: that is the source code, with no plugin inside.

Close Live before you start, then pick one way.

### Windows: installer

The **RevRev-Windows-Installer** artifact of the same run holds a setup program for beta testers. It puts the plugin in the right folder and removes the older version called Dice FX. It isn't signed, so Windows may warn you: choose **More info**, then **Run anyway**. Then [turn it on in Live](#turn-it-on-in-live).

### Windows: by hand

1. Right-click the zip and choose **Extract All**.
2. Copy the whole `RevRev.vst3` folder into `C:\Program Files\Common Files\VST3`. Choose **Continue** when Windows asks for permission.
3. If `Dice FX.vst3` is in that folder, delete it. It is the same plugin under its old name, and Live can't tell the two apart. Sets and presets saved with it open in RevRev.
4. [Turn it on in Live](#turn-it-on-in-live).

### Windows: copy-paste commands

Right-click the Start button, open **Terminal (Admin)**, and paste this. It finds the plugin in Downloads, Desktop or Documents, zipped or already unzipped, and removes the older version called Dice FX.

```powershell
& {
  $ErrorActionPreference = "Stop"
  $target = "C:\Program Files\Common Files\VST3\RevRev.vst3\Contents\x86_64-win\RevRev.vst3"

  $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole("Administrators")
  if (-not $admin) { throw "Open Terminal (Admin) and paste this again." }

  $downloads = (Get-ItemProperty "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Shell Folders")."{374DE290-123F-4565-9164-39C4925E467B}"
  $folders = @($downloads, "$HOME\Downloads", [Environment]::GetFolderPath("Desktop"), [Environment]::GetFolderPath("MyDocuments")) |
    Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique
  Write-Host "Searching: $($folders -join ', ')"
  $files = @(Get-ChildItem $folders -Recurse -File -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending)

  Add-Type -AssemblyName System.IO.Compression.FileSystem
  foreach ($file in $files) {
    if ($file.Name -eq "RevRev.vst3") {
      New-Item (Split-Path $target) -ItemType Directory -Force | Out-Null
      Copy-Item -LiteralPath $file.FullName $target -Force
    } elseif ($file.Extension -eq ".zip") {
      try { $zip = [IO.Compression.ZipFile]::OpenRead($file.FullName) } catch { continue }
      try {
        $entry = $zip.Entries | Where-Object Name -eq "RevRev.vst3" | Select-Object -First 1
        if (-not $entry) { continue }
        New-Item (Split-Path $target) -ItemType Directory -Force | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $true)
      } finally { $zip.Dispose() }
    } else { continue }
    Unblock-File -LiteralPath $target
    $old = "C:\Program Files\Common Files\VST3\Dice FX.vst3"
    if (Test-Path $old) { Remove-Item $old -Recurse -Force; Write-Host "Removed the older version, Dice FX" }
    Write-Host "Installed from $($file.FullName)"
    Get-Item -LiteralPath $target
    return
  }

  Write-Host "The plugin is not in those folders. Related files found:"
  $files | Where-Object { $_.Name -match "revrev|dice" -or $_.Extension -in ".zip", ".crdownload", ".partial" } |
    Select-Object -First 15 | ForEach-Object { Write-Host "  $($_.FullName) ($($_.Length) bytes)" }
  throw "Download the RevRev-Windows artifact (about 9 MB), not Code > Download ZIP."
}
```

The output shows the installed plugin file. Then [turn it on in Live](#turn-it-on-in-live).

### Copy-paste prompt for an AI assistant

Paste this into an assistant that can run commands on your computer, such as Claude Code:

```text
Install the RevRev audio plugin on this Windows PC for Ableton Live.

1. Find RevRev-Windows.zip in my Downloads folder. If it isn't there, ask me where it is. Don't download it from anywhere else.
2. Check that Ableton Live is closed. If it's open, ask me to save and close it. Don't close it yourself.
3. Unblock the zip and extract it to a temporary folder.
4. Copy the whole "RevRev.vst3" folder into C:\Program Files\Common Files\VST3, replacing an older RevRev if there is one. If "Dice FX.vst3" is there, delete it: it is the same plugin under its old name. This needs administrator rights, so ask me to approve it.
5. Confirm that "RevRev.vst3" is in that folder and contains Contents\x86_64-win\RevRev.vst3.
6. Don't change or delete any other plugin.

Then tell me how to finish in Live: Settings > Plug-Ins, turn on "Use VST3 Plug-In System Folders", press Rescan, and drag RevRev onto an audio track.
```

### Mac: copy-paste commands

You need the **RevRev-Mac** artifact, which works on Apple silicon and Intel. It is made only on request: under [Actions](https://github.com/jennyyjung/dice-fx/actions), choose **Build > Run workflow** and tick **Also build on macOS**.

Download it to your Downloads folder, quit Live, and paste this into Terminal. If macOS asks whether Terminal may open Downloads, choose **Allow**.

```bash
(
  set -e
  plugins=~/Library/Audio/Plug-Ins/VST3
  found=$(find ~/Downloads -maxdepth 2 \( -name 'RevRev-Mac*.zip' -o -name 'RevRev*.vst3.zip' -o -name 'RevRev.vst3' \) -print0 | xargs -0 ls -td | head -1)
  test -n "$found" || { echo "RevRev-Mac is not in your Downloads folder."; exit 1; }
  work=$(mktemp -d)
  case "$found" in
    *.zip) ditto -x -k "$found" "$work" ;;
    *) ditto "$found" "$work/RevRev.vst3" ;;
  esac
  inner=$(find "$work" -maxdepth 1 -name 'RevRev*.vst3.zip')
  test -z "$inner" || ditto -x -k "$inner" "$work"
  mkdir -p "$plugins"
  rm -rf "$plugins/RevRev.vst3" "$plugins/Dice FX.vst3"
  ditto "$work/RevRev.vst3" "$plugins/RevRev.vst3"
  xattr -cr "$plugins/RevRev.vst3"
  echo "Installed $plugins/RevRev.vst3"
)
```

This also removes the older version called Dice FX, and clears the download flag that makes macOS block plugins without an Apple signature. Then [turn it on in Live](#turn-it-on-in-live).

### Mac: build it yourself

You need access to this repo, Xcode and [CMake](https://cmake.org/download/). Paste this into Terminal. The last line removes the older version called Dice FX, if you have it.

```bash
git clone https://github.com/jennyyjung/dice-fx.git
cd dice-fx
cmake -S . -B build -DREVREV_BUILD_TESTS=OFF
cmake --build build --config Release --parallel
mkdir -p ~/Library/Audio/Plug-Ins/VST3
rm -rf ~/Library/Audio/Plug-Ins/VST3/RevRev.vst3
cp -R "build/RevRev_artefacts/Release/VST3/RevRev.vst3" ~/Library/Audio/Plug-Ins/VST3/
codesign --force --deep --sign - ~/Library/Audio/Plug-Ins/VST3/RevRev.vst3
rm -rf ~/Library/Audio/Plug-Ins/VST3/"Dice FX.vst3"
```

Don't skip the `codesign` line. The build adds a file after it signs the plugin, and Live leaves out a plugin whose signature doesn't match.

### Turn it on in Live

1. Open Live and go to **Settings > Plug-Ins**.
2. Turn on **Use VST3 Plug-In System Folders**, then press **Rescan**.
3. Find **RevRev** under **Plug-Ins** in the browser and drag it onto an audio track.

**Not showing up?** Check that `RevRev.vst3` sits directly inside the `VST3` folder, not inside another folder, then rescan.

On a Mac, Live's reason is in `~/Library/Preferences/Ableton/Live <version>/PluginScanner.txt`. If it says `a sealed resource is missing or invalid`, run the `codesign` line above and restart Live.

## Build from source

Needs CMake 3.22 or later and a C++20 compiler. CMake downloads JUCE and Catch2.

```
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The VST3 and the Standalone test player end up in `build/RevRev_artefacts/Release`.

GitHub Actions builds, tests and validates a Windows version on every push. Download it from the run's **RevRev-Windows** artifact.

Never enable fast-math: it removes the NaN checks that protect the output.
