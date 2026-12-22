# Dice FX

A playful reverse delay for Ableton Live: load it, pick a preset, turn the die.

**Status:** the reverse delay works, with a rhythm pattern and an on/off switch for every module. It has two factory presets, Halo and Undertow, both approved by ear.

- [What makes up a reverse delay](docs/REVERSE_DELAY.md)
- [Spec](docs/SPEC.md)
- [Build plan](docs/BUILD_PLAN.md)
- [Test sheet](docs/TESTING.md)
- [Safety review](docs/SAFETY_REVIEW.md)
- [How to install](#how-to-install)

## How to install

You need Ableton Live and the file `DiceFX-Windows.zip`. The repo is private, so either ask bisu for the zip, or, if you have access, open the newest green run under [Actions](https://github.com/jennyyjung/dice-fx/actions) and download the **DiceFX-Windows** artifact. Don't use **Code > Download ZIP**: that is the source code, with no plugin inside.

Close Live before you start, then pick one way.

### Windows: by hand

1. Right-click the zip and choose **Extract All**.
2. Copy the whole `Dice FX.vst3` folder into `C:\Program Files\Common Files\VST3`. Choose **Continue** when Windows asks for permission.
3. [Turn it on in Live](#turn-it-on-in-live).

### Windows: copy-paste commands

Right-click the Start button, open **Terminal (Admin)**, and paste this. It finds the plugin in Downloads, Desktop or Documents, zipped or already unzipped.

```powershell
& {
  $ErrorActionPreference = "Stop"
  $target = "C:\Program Files\Common Files\VST3\Dice FX.vst3\Contents\x86_64-win\Dice FX.vst3"

  $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole("Administrators")
  if (-not $admin) { throw "Open Terminal (Admin) and paste this again." }

  $downloads = (Get-ItemProperty "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Shell Folders")."{374DE290-123F-4565-9164-39C4925E467B}"
  $folders = @($downloads, "$HOME\Downloads", [Environment]::GetFolderPath("Desktop"), [Environment]::GetFolderPath("MyDocuments")) |
    Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique
  Write-Host "Searching: $($folders -join ', ')"
  $files = @(Get-ChildItem $folders -Recurse -File -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending)

  Add-Type -AssemblyName System.IO.Compression.FileSystem
  foreach ($file in $files) {
    if ($file.Name -eq "Dice FX.vst3") {
      New-Item (Split-Path $target) -ItemType Directory -Force | Out-Null
      Copy-Item -LiteralPath $file.FullName $target -Force
    } elseif ($file.Extension -eq ".zip") {
      try { $zip = [IO.Compression.ZipFile]::OpenRead($file.FullName) } catch { continue }
      try {
        $entry = $zip.Entries | Where-Object Name -eq "Dice FX.vst3" | Select-Object -First 1
        if (-not $entry) { continue }
        New-Item (Split-Path $target) -ItemType Directory -Force | Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $target, $true)
      } finally { $zip.Dispose() }
    } else { continue }
    Unblock-File -LiteralPath $target
    Write-Host "Installed from $($file.FullName)"
    Get-Item -LiteralPath $target
    return
  }

  Write-Host "The plugin is not in those folders. Related files found:"
  $files | Where-Object { $_.Name -match "dice" -or $_.Extension -in ".zip", ".crdownload", ".partial" } |
    Select-Object -First 15 | ForEach-Object { Write-Host "  $($_.FullName) ($($_.Length) bytes)" }
  throw "Download the DiceFX-Windows artifact (about 9 MB), not Code > Download ZIP."
}
```

The output shows the installed plugin file. Then [turn it on in Live](#turn-it-on-in-live).

### Copy-paste prompt for an AI assistant

Paste this into an assistant that can run commands on your computer, such as Claude Code:

```text
Install the Dice FX audio plugin on this Windows PC for Ableton Live.

1. Find the plugin in my Downloads, Desktop or Documents folder. It is either DiceFX-Windows.zip or an already extracted "Dice FX.vst3" folder. The name may differ, so check that it contains Contents\x86_64-win\Dice FX.vst3. If there are several, use the newest. Ignore dice-fx-main.zip and similar: that is the source code, with no plugin inside. If you find nothing, ask me where it is. Don't download it from anywhere else.
2. Check that Ableton Live is closed. If it's open, ask me to save and close it. Don't close it yourself.
3. If it's a zip, unblock it and extract it to a temporary folder. If it's already extracted, unblock the files inside.
4. Copy the whole "Dice FX.vst3" folder into C:\Program Files\Common Files\VST3, replacing an older Dice FX if there is one. This needs administrator rights, so ask me to approve it.
5. Confirm that C:\Program Files\Common Files\VST3\Dice FX.vst3\Contents\x86_64-win\Dice FX.vst3 exists and is the copy you just installed.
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
