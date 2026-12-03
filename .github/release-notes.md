## Downloads

- **Windows:** AngryBirdsCollection-v2.0.0-windows-x64.zip
- **Linux and Steam Deck:** AngryBirdsCollection-v2.0.0-linux-x86_64.AppImage (or the `.tar.xz` of the same files)
- Already playing v0.1.0? Update from inside the launcher. Your installed games, settings and saves are kept.

No game files are included: you need your own Xbox 360 discs of Angry Birds Trilogy (title ID `415608E4`) with its Title Update 2, and of Angry Birds Star Wars (title ID `41560901`). Getting started is in the [README](https://github.com/TekRantGaming/angry-birds-re-hatched-collection#readme).

A rebuild of all four games on the ReXGlue SDK v0.12.0.

### New
- **Title Update 2** is now installed with the Trilogy (it is required: Classic, Seasons and Rio are built on it), and the **Anger Management** and **Fowl Tempered** DLC packs can be added from your own copies: either, both or neither. They add Seasons' Ham'o'ween and more episodes to Classic and Seasons.
- **No shader stutter**: each game's shaders are built on your PC, for your graphics card, straight after setup (under a minute, out of sight: the game window doesn't appear). They are checked before every start and built again if anything has damaged them.
- **Fully portable**: everything (game files, settings, saves, logs, caches) stays in the folder you unzip, or beside the AppImage on Linux. Nothing goes in AppData, Documents or your home folder.
- **Linux and Steam Deck**: a native AppImage, and a `.tar.xz` of the same files. Needs glibc 2.38 or newer (Ubuntu 24.04, Fedora 39, SteamOS 3.6, Bazzite).
- **RecompLauncher** support (`recomplauncher.json` is in the release), with a tile for each of the four games.
- **Frame counter**: shows the game's frame rate in the corner. Turn it on in Display, or press **F3** while you play.
- The launcher has its icon and version information, and the licences of everything the collection is built from are in the `licenses` folders.

### Changed
- **Upscaler removed**: ReXGlue SDK v0.12 has no AMD FSR 1 or NVIDIA NIS, so the Upscaler setting is gone. Resolution, FXAA and texture filtering are still there.
- **Achievement pop-ups** are now the SDK's in-game pop-up with the TRG chime (sound and volume in the launcher's settings).
- Your saves now live in the collection's folder (`games\ab_trilogy\user` and `games\ab_starwars\user`) instead of `Documents`.

### Coming from v0.1.0
Update from the v0.1.0 launcher as usual: it installs v2.0 into the same folder and restarts into the new launcher. Your installed games and settings stay where they are, and your saves are copied in from `Documents\ab_trilogy` and `Documents\ab_starwars` (the old copy is left as it was). Then set up Title Update 2 for Classic, Seasons and Rio, which v2.0 needs, and any DLC packs.

You can also download v2.0 fresh: unzip it to a new folder and press **Play** on each game.

### Antivirus false positives
Version 2.0 scans clean. Some antivirus programs that are not up to date may still flag angry_birds_launcher.exe as malware. This is a false positive: older machine learning detections can mistake parts of a program, such as its updater and its program icon, for something harmful. The fix is to update your antivirus to its latest version.

If you use Kaspersky and cannot update it, Kaspersky's free online check (OpenTIP) shows the file is safe.

Clean scans for this release:
- angry_birds_launcher.exe: [VirusTotal](https://www.virustotal.com/gui/file/0d57cfe7ea8701916523b3d669b1c7f50984dfe041f806bb7ae76a0072206cbc?nocache=1), [Kaspersky OpenTIP](https://opentip.kaspersky.com/0D57CFE7EA8701916523B3D669B1C7F50984DFE041F806BB7AE76A0072206CBC/?tab=upload)
- AngryBirdsCollection-v2.0.0-windows-x64.zip: [VirusTotal](https://www.virustotal.com/gui/file/abc0cd005b6faa9b312b1720b6591eaa455d223384afe062f90d59a85d8c4593?nocache=1)

### SHA-256
- `AngryBirdsCollection-v2.0.0-windows-x64.zip`: `abc0cd005b6faa9b312b1720b6591eaa455d223384afe062f90d59a85d8c4593`
- `AngryBirdsCollection-v2.0.0-linux-x86_64.AppImage`: `fb571f087c89935b544b6c3f947ba1634141db445bc5f7cc28447ea7524510f0`
- `AngryBirdsCollection-v2.0.0-linux-x86_64.tar.xz`: `cf5c3ac182b2860452659a3f790ffe695295837203dfbbec3ec4dce20a04eb48`

The same hashes are in `SHA256SUMS.txt` in the release.

Bug reports and news: [TekRantGaming Discord](https://discord.gg/8eakYSvBZS)
