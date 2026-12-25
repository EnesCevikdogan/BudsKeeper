![BudsKeeper — Auto Switch for Windows 11](docs/banner.svg)

<div align="center">

**English** · [Türkçe](README.tr.md)　 |　 [Download v0.1.0](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.0/BudsKeeper-0.1.0-win-x64.zip) · [Release notes](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.0) · [Report an issue](https://github.com/EnesCevikdogan/BudsKeeper/issues)

</div>

# BudsKeeper

**Paired in Windows, but listed as unsupported in Galaxy Connect?** BudsKeeper helps when Galaxy Connect loses the local flag that lets your earbuds participate in Auto Switch. It watches the devices you choose and restores that flag when needed. Samsung still handles the switch between your phone and PC.

**Windows 11 x64** · **211 KB executable** · **No admin rights** · **No telemetry**

> [!IMPORTANT]
> This is an unofficial workaround for one specific symptom. It cannot add Auto Switch to incompatible hardware or repair Samsung Cloud sync. If switching already works reliably, leave your settings as they are.

## Get started

1. **Pair your Buds.** Connect them to Windows and open **Galaxy Connect → Auto Switch**. Check that your phone and PC use the same Samsung account.
2. **[Download the Windows ZIP](https://github.com/EnesCevikdogan/BudsKeeper/releases/download/v0.1.0/BudsKeeper-0.1.0-win-x64.zip)** and extract it. Keep `BudsKeeper.exe` in a permanent folder such as `%LOCALAPPDATA%\Programs\BudsKeeper`. Windows will launch it from this location at sign-in.
3. **Choose your earbuds.** Open the EXE, select one device and click **Enable**. Review the prompt before confirming. Repeat for any additional devices. Close the window to leave the watcher running.
4. **Reopen Auto Switch.** If the toggle appears, turn it on. Pause playback on the PC and start a video on the phone. Then pause the phone and play something on the PC. Leave the Bluetooth menus alone during the test.

The app is unsigned. You can check the SHA-256 values on the [release page](https://github.com/EnesCevikdogan/BudsKeeper/releases/tag/v0.1.0) or [build it yourself](#build-and-test). The interface uses Turkish for Turkish Windows language or regional settings and English otherwise.

## What to expect

| In BudsKeeper | What to do |
| --- | --- |
| **No paired Buds found** | Open Galaxy Connect once after pairing, then click **Refresh**. An unrecognized record format is also skipped. |
| **Auto Switch setting not created yet** | Click **Enable** for a one-time first attempt. Reopen Galaxy Connect so it can create the preference. |
| **Auto Switch disabled in Galaxy Connect** | Turn it on in Galaxy Connect if you want switching. BudsKeeper respects an explicit off setting. |
| **Watching** and **Local flag on** | The local setting is ready. Test actual playback in both directions. |
| **Unavailable or unpaired** | Disable the old entry. After pairing again, select the new entry and enable it. |

**Compatibility so far** · Two-way playback switching was observed with Galaxy Buds4 Pro and a Galaxy S24+ on a Windows 11 PC using Galaxy Connect 4.6.1327.0. Multiple devices and other model codes were tested with simulated registry records. Real-world results on other hardware are still unverified.

## How it works

BudsKeeper waits for Windows registry notifications instead of repeatedly scanning for devices. It has no audio hooks, network client or Bluetooth connection logic. It neither changes the default audio output nor patches Samsung files.

| Current-user registry location | Access |
| --- | --- |
| `Software\Samsung\SamsungSettingsExtension\BudsDeviceInfo` | Reads paired entries. Changes only the selected entry’s `IsCloudData` boolean. |
| `Software\Samsung\SamsungSettingsExtension\AutoSwitchData` | Reads `OnOff`. Background corrections require `true`. |
| `Software\BudsKeeper` | Stores local selection IDs, model codes and whether the helper changed the flag. |
| `Software\Microsoft\Windows\CurrentVersion\Run` | Uses one `BudsKeeper` value to start the watcher at sign-in. |

The watcher checks the model and pairing again before writing. It uses registry transactions and limits background repairs to five per device per minute. Each Windows profile has its own selections. Configure a second PC locally without copying registry records.

## Pause, remove or update

Open `BudsKeeper.exe`, select a watched device and click **Disable**. If the helper changed its flag, a prompt offers two choices.

- **No** keeps the current value. Choose this if Samsung Cloud may have synced since setup.
- **Yes** resets only that device’s local flag to `false`. This may put the device back in the unsupported list.

Removing the last selection stops the watcher and removes its startup entry. Close the window before deleting, replacing or moving the EXE. To stop the watcher temporarily, run `BudsKeeper.exe /stop`. It can resume at the next sign-in or when you click **Enable** again.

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

Tests use a dedicated `HKCU\Software\BudsKeeper_Test_A65BF3` tree and a simulated startup entry. They cover discovery, malformed data, multiple devices, startup, preferences and removal. They do not test physical Bluetooth handoff.

## Help improve compatibility

[Open an issue](https://github.com/EnesCevikdogan/BudsKeeper/issues/new) with your Buds model, Windows build, Galaxy Connect version and which direction failed. Please redact device names, Bluetooth addresses and account details. Keep registry exports private.

<sub>Independent project. BudsKeeper is not affiliated with or endorsed by Samsung.</sub>
