![BudsKeeper — Auto Switch for Windows 11](docs/banner.svg)

<div align="center">

**English** · [Türkçe](README.tr.md)　 |　 [Download v0.1.1](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.1/BudsKeeper.exe) · [Release notes](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.1) · [Report an issue](https://github.com/EnesCevikdogan/BudsKeeper/issues)

</div>

# BudsKeeper

**Samsung Galaxy Buds Auto Switch not working on Windows 11?** If your earbuds play audio over Bluetooth but Galaxy Connect lists them as unsupported, BudsKeeper may help. It restores the local setting Galaxy Connect uses to recognize your selected Buds. Samsung handles the audio switch between your phone and PC.

**Windows 11 x64** · **Single EXE** · [GPLv3](LICENSE) · **No admin rights** · **No telemetry**

> [!IMPORTANT]
> This is an unofficial workaround for one specific symptom. It cannot add Auto Switch to incompatible hardware or repair Samsung Cloud sync. If switching already works reliably, leave your settings as they are.

## How to use Galaxy Buds Auto Switch on a non-Samsung PC

1. **Pair your Buds.** Connect them to Windows and open **Galaxy Connect → Auto Switch**. Check that your phone and PC use the same Samsung account.
2. **[Download BudsKeeper.exe](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.1/BudsKeeper.exe)** and run the downloaded file. Opening it only displays the device list. There is nothing to extract.
3. **Choose a device and click Enable.** Review the destination and confirm. BudsKeeper installs for your Windows account, creates a Start menu shortcut and runs the installed copy at sign-in. Enable other devices one at a time.
4. **Reopen Auto Switch** in Galaxy Connect. If the toggle appears, turn it on and [test both directions](#my-galaxy-buds-wont-switch-automatically-between-phone-and-pc).

After successful setup, use **Start → BudsKeeper**. The download can be deleted. The installed copy stays at `%LOCALAPPDATA%\Programs\BudsKeeper\BudsKeeper.exe`.

The app is unsigned. GitHub displays the SHA-256 digest beside the EXE on the [release page](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.1). You can also [build it yourself](#build-and-test). The interface uses Turkish for Turkish Windows language or regional settings and English otherwise.

## Troubleshooting

### Galaxy Connect shows my Buds as unsupported

Check whether your Buds can play audio when you connect them manually. If they can, open **Start → BudsKeeper** and click **Refresh**. The device status tells you what to check next.

| In BudsKeeper | What to do |
| --- | --- |
| **No paired Buds found** | Open Galaxy Connect once after pairing, then click **Refresh**. An unrecognized record format is also skipped. |
| **Auto Switch setting not created yet** | Click **Enable** for a one-time first attempt. Reopen Galaxy Connect so it can create the preference. |
| **Auto Switch disabled in Galaxy Connect** | Turn it on in Galaxy Connect if you want switching. BudsKeeper respects an explicit off setting. |
| **Watching** and **Local flag on** | The local setting is ready. Test actual playback in both directions. |
| **Unavailable or unpaired** | Disable the old entry. After pairing again, select the new entry and enable it. |

### My Galaxy Buds won’t switch automatically between phone and PC

- **PC → phone** · Pause playback on Windows, then start a video on your phone.
- **Phone → PC** · Pause the video, then play audio on Windows.

Let Galaxy Connect handle both connections during the test. If only one direction works, note which device was playing first and whether the Buds stayed in the supported list. A **Local flag on** status confirms the Windows setting only.

**Compatibility so far** · Two-way playback switching was observed with Galaxy Buds4 Pro and a Galaxy S24+ on a non-Samsung Windows 11 laptop using Galaxy Connect 4.6.1327.0. Multiple devices and other model codes were tested with simulated registry records. Real-world results on other hardware are still unverified.

## How it works

BudsKeeper waits for Windows registry notifications instead of repeatedly scanning for devices. It has no audio hooks, network client or Bluetooth connection logic. It neither changes the default audio output nor patches Samsung files.

| Current-user registry location | Access |
| --- | --- |
| `Software\Samsung\SamsungSettingsExtension\BudsDeviceInfo` | Reads paired entries. Changes only the selected entry’s `IsCloudData` boolean. |
| `Software\Samsung\SamsungSettingsExtension\AutoSwitchData` | Reads `OnOff`. Background corrections require `true`. |
| `Software\BudsKeeper` | Stores local selection IDs, model codes and whether the helper changed the flag. |
| `Software\Microsoft\Windows\CurrentVersion\Run` | Uses one `BudsKeeper` value to start the watcher at sign-in. |

The watcher checks the model and pairing again before writing. It uses registry transactions and limits background repairs to five per device per minute. Each Windows profile has its own selections. Configure a second PC locally without copying registry records.

## Update from v0.1.0

Close the old manager window, download the new EXE and open it. Select a paired device, click **Enable** and confirm the update. Your selections are preserved. The login entry now points to the installed copy, even if the old path was inside a temporary folder. Once the new version works, you can remove any old portable copy outside the installation folder.

## Pause or remove

Open `BudsKeeper.exe`, select a watched device and click **Disable**. If the helper changed its flag, a prompt offers two choices.

- **No** keeps the current value. Choose this if Samsung Cloud may have synced since setup.
- **Yes** resets only that device’s local flag to `false`. This may put the device back in the unsupported list.

Disabling the last device stops the watcher and removes its sign-in entry and Start menu shortcut. Close the manager, then delete `%LOCALAPPDATA%\Programs\BudsKeeper\BudsKeeper.exe` to finish removal. For a temporary stop, run `BudsKeeper.exe /stop` from the installation folder. The watcher resumes at the next sign-in or when you enable a device again.

## Build and test

Use the **x64 Native Tools Command Prompt for Visual Studio 2022** with the C++ build tools and Windows SDK. From the repository root, run the following commands.

```bat
build.cmd
build.cmd test
```

The release binary is `build\BudsKeeper.exe`. The second command builds an isolated test executable. Run the integration suite from PowerShell in the same folder.

```powershell
.\tests\Integration.ps1
```

Tests use a dedicated `HKCU\Software\BudsKeeper_Test_A65BF3` tree and a simulated startup entry. They cover installation from a temporary folder, shortcut creation, removing the download, the offline license dialog, discovery, malformed data, multiple devices, startup, preferences and removal. They do not test physical Bluetooth handoff.

## Help improve compatibility

[Open an issue](https://github.com/EnesCevikdogan/BudsKeeper/issues/new) with your Buds model, Windows build, Galaxy Connect version and which direction failed. Please redact device names, Bluetooth addresses and account details. Keep registry exports private.

## License

Copyright © 2026 EnesCevikdogan. BudsKeeper is distributed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`), without warranty. Click **License** in the app for the full text. [Source for v0.1.1](https://github.com/EnesCevikdogan/BudsKeeper/tree/v0.1.1).

<sub>Independent project. BudsKeeper is not affiliated with or endorsed by Samsung.</sub>
