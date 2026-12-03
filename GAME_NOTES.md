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

**Fix the launch freeze and the landscape orientation problems**:

Global ver.

```bash
EXECUTABLE=~/Library/Containers/io.playcover.PlayCover/Applications/com.proximabeta.nikke.app/Frameworks/UnityFramework.framework/UnityFramework
FUNC_ADDR=$(otool -oV $EXECUTABLE | awk '/INTLUtilsIOS/{found=1} found && /swizzlingOriginalClass:swizzledClass:originalSEL:swizzledSEL:/{f=1} f && /imp/{print $2; exit}')
printf '\xC0\x03\x5F\xD6' | dd of=$EXECUTABLE bs=1 seek=$(($FUNC_ADDR)) conv=notrunc
FUNC_ADDR=$(otool -oV $EXECUTABLE | awk '/UnityDefaultViewController/{found=1} found && /supportedInterfaceOrientations/{f=1} f && /imp/{print $2; exit}')
printf '\x00\x03\x80\xD2\xC0\x03\x5F\xD6' | dd of=$EXECUTABLE bs=1 seek=$(($FUNC_ADDR)) conv=notrunc
codesign -fs- $EXECUTABLE
```

<br/>

HK/MO/TW ver.

```bash
EXECUTABLE=~/Library/Containers/io.playcover.PlayCover/Applications/com.gamamobi.nikke.app/Frameworks/UnityFramework.framework/UnityFramework
FUNC_ADDR=$(otool -oV $EXECUTABLE | awk '/INTLUtilsIOS/{found=1} found && /swizzlingOriginalClass:swizzledClass:originalSEL:swizzledSEL:/{f=1} f && /imp/{print $2; exit}')
printf '\xC0\x03\x5F\xD6' | dd of=$EXECUTABLE bs=1 seek=$(($FUNC_ADDR)) conv=notrunc
FUNC_ADDR=$(otool -oV $EXECUTABLE | awk '/UnityDefaultViewController/{found=1} found && /supportedInterfaceOrientations/{f=1} f && /imp/{print $2; exit}')
printf '\x00\x03\x80\xD2\xC0\x03\x5F\xD6' | dd of=$EXECUTABLE bs=1 seek=$(($FUNC_ADDR)) conv=notrunc
codesign -fs- $EXECUTABLE
```

<br/>

CN ver.

```bash
EXECUTABLE=~/Library/Containers/io.playcover.PlayCover/Applications/com.tencent.nikke.app/Frameworks/UnityFramework.framework/UnityFramework
FUNC_ADDR=$(otool -oV $EXECUTABLE | awk '/UnityDefaultViewController/{found=1} found && /supportedInterfaceOrientations/{f=1} f && /imp/{print $2; exit}')
printf '\x00\x03\x80\xD2\xC0\x03\x5F\xD6' | dd of=$EXECUTABLE bs=1 seek=$(($FUNC_ADDR)) conv=notrunc
codesign -fs- $EXECUTABLE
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
