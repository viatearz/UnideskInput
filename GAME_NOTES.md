# Per-game instructions

## Arknights: Endfield

**Fix the crash about a minute after launch**: open the Bypass settings and
enable `Prevent usleep call spamming`.

## Lumin: Echo of Spacetime

**Fix a crash on launch**:

```bash
EXECUTABLE=~/Library/Containers/io.playcover.PlayCover/Applications/com.zhuziplay.lvmengnew.op.app/Frameworks/UnityFramework.framework/UnityFramework
FUNC_ADDR=$(otool -oV $EXECUTABLE | awk '/o0_ooo0o0/{found=1} found && /o0_oaoao0/{f=1} f && /imp/{print $2; exit}')
printf '\xC0\x03\x5F\xD6' | dd of=$EXECUTABLE bs=1 seek=$(($FUNC_ADDR)) conv=notrunc
codesign -fs- $EXECUTABLE
```

## NIKKE

**Fix the launch freeze and the landscape orientation problems**: download
`nikke_playcover_patch.sh` from the
[gist](https://gist.github.com/viatearz/fdf62d210eb722a2f055f550d9ff3cc1) into
your Downloads folder, then run:

```bash
sh ~/Downloads/nikke_playcover_patch.sh
```

## Zenless Zone Zero

**Fix the viewport not filling the window**:

Method 1: right-click the game → Graphics settings → Resolution → select
`Resizable`.

Method 2: set `UIRequiresFullScreen` in the app's `Info.plist`; pick the
command matching your server.

CN ver.

```bash
/usr/libexec/PlistBuddy -c "Set :UIRequiresFullScreen true" ~/Library/Containers/io.playcover.PlayCover/Applications/com.miHoYo.Nap.app/Info.plist
```

Global ver.

```bash
/usr/libexec/PlistBuddy -c "Set :UIRequiresFullScreen true" ~/Library/Containers/io.playcover.PlayCover/Applications/com.HoYoverse.Nap.app/Info.plist
```

**Enable the plugin**: open the in-game settings and set the UI layout to
"Keyboard & Mouse".

**Disable the plugin**: set the UI layout back to "Touch", then remove the
plugin in PlayCover's Misc settings. If that does not work, right-click the
game → Show App Data, open `Zenless Zone Zero/Data/Documents/LocalStorage` and
delete `GENERAL_DATA.bin` to restore the touch layout.
