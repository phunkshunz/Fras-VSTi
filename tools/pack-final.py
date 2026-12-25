#!/usr/bin/env python3
"""FRAS final format split; only repack verified native binaries, never patch them."""
import copy, hashlib, io, json, os, pathlib, plistlib, re, stat, sys, zipfile
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.utils import ImageReader
from reportlab.pdfgen import canvas
from PIL import Image

VERSION = "1.2.2"
NAME = "FRAS"
VENDOR = "Phunkshunz Audio"
IN = pathlib.Path("downloaded")
OUT = pathlib.Path("final")
OUT.mkdir(exist_ok=True)
PANEL = pathlib.Path("panel/panel_en.png")
PANEL_SV = pathlib.Path("panel/panel_sv.png")
LOGO = pathlib.Path("logo.png")
assert PANEL.is_file() and PANEL_SV.is_file() and LOGO.is_file(), "Missing genuine panel or official brand logo"
Image.open(PANEL).verify()
Image.open(PANEL_SV).verify()
Image.open(LOGO).verify()
FORMATS={"OSX":{"VST3":".vst3","CLAP":".clap","AU":".component"},
         "WIN":{"VST3":".vst3","CLAP":".clap"},
         "LINUX":{"VST3":".vst3","CLAP":".clap"}}
EXPECTED_CIDS = {"ABCDEF019182FAEB50686E6B46726173", "ABCDEF011234ABCD50686E6B46726173", "ABCDEF01C0DEF00D50686E6B46726173"}
sha=lambda b:hashlib.sha256(b).hexdigest()
summary=[]
manual_path=OUT/f"{NAME}_{VERSION}_USER_MANUAL.pdf"

def wrap(c, text, x, y, w=480, size=10.4, leading=15.5):
    c.setFont("Helvetica",size); c.setFillColor(colors.HexColor("#2b3234"))
    for paragraph in text.split("\n"):
        line=""
        for word in paragraph.split():
            test=(line+" "+word).strip()
            if line and c.stringWidth(test,"Helvetica",size)>w:
                c.drawString(x,y,line);y-=leading;line=word
            else:line=test
        if line:c.drawString(x,y,line);y-=leading
        y-=5
    return y
def head(c, n, title, kicker="MASKINHALLEN  /  AUDIO EFFECT"):
    w,h=A4
    c.setFillColor(colors.HexColor("#f8f6f0"));c.rect(0,0,w,h,stroke=0,fill=1)
    c.drawImage(str(LOGO),40,h-103,width=160,height=50,mask="auto",preserveAspectRatio=True)
    c.setFillColor(colors.HexColor("#c87931"));c.rect(40,h-122,w-80,3,stroke=0,fill=1)
    c.setFont("Helvetica-Bold",9);c.setFillColor(colors.HexColor("#596060"));c.drawString(40,h-148,kicker)
    c.setFont("Helvetica-Bold",28);c.setFillColor(colors.HexColor("#252b2d"));c.drawString(40,h-181,title)
    c.setFont("Helvetica",9);c.setFillColor(colors.HexColor("#596060"));c.drawString(40,26,f"FRÄS {VERSION}  |  {VENDOR}   •   phunkshunzaudio.se");c.drawRightString(w-40,26,str(n))
    return h-220
def sec(c,y,title,body):
    c.setFillColor(colors.HexColor("#a45d27"));c.setFont("Helvetica-Bold",13);c.drawString(40,y,title)
    return wrap(c,body,40,y-19)-10
c=canvas.Canvas(str(manual_path),pagesize=A4)
c.setTitle(f"FRÄS {VERSION} — English user manual")
c.setAuthor(VENDOR)
y=head(c,1,"FRÄS — Quick start")
y=sec(c,y,"A geometric rhythm effect","Four independently timed polygon lanes turn incoming audio into syncopated pulses. Each corner triggers an effect; combine lanes with different corner counts, rotation and speed to create evolving polyrhythms. FRÄS is an audio effect, not an instrument.")
y=sec(c,y,"1  Install","Choose one ZIP for your OS and plug-in format. Extract the complete folder and close your DAW. Run its installer or copy the named plug-in into the matching standard folder listed in README.txt. Mac: Intel and Apple Silicon, macOS 11 or later; this build is ad-hoc signed, not notarized. Windows and Linux: x64. Open the host and rescan its plug-ins if necessary.")
y=sec(c,y,"2  Insert and activate","Insert FRAS as an audio effect on a track with existing audio. Use a valid purchased key if the activation dialog requests it. No keys are included in these downloads. Existing activation and plug-in identities are unchanged.")
y=sec(c,y,"3  Start simply","Press play in your DAW. Begin with one active shape, POP or SKÄR, a few corners, low depth and a conservative output level. Rotate the shape until the effect accents fall between the kick hits. Increase the Mix control gradually; adjust output level to prevent clipping.")
y=sec(c,y,"4  Add contrast","Enable a second lane with a different number of corners. Use a different effect and lower depth; turn on bass protection if needed. The wheel and rhythm strip show the current pattern. Save the project or a scene before experimenting with randomization.")
assert y>45
c.showPage()
y=head(c,2,"The working panel")
im=Image.open(PANEL);iw,ih=im.size
w=515;hh=min(w*ih/iw,315);w=hh*iw/ih
c.drawImage(str(PANEL),(A4[0]-w)/2,y-hh,width=w,height=hh,mask="auto");y-=hh+20
c.setFillColor(colors.HexColor("#596060"));c.setFont("Helvetica-Oblique",9);c.drawString(40,y,"Actual English editor render from the native build; activation dialog omitted.")
y-=30
y=sec(c,y,"Central wheel and strip","A full rotation is one selected cycle: half, one, two or four bars. Corners represent hits; hollow corners indicate hits omitted by Chaos. The rhythm strip gives a linear view of the same travel, including kick timing.")
y=sec(c,y,"Four shape lanes","Choose an effect and condition; adjust corners (1–16), rotation, autonomous spin, depth, tone and length. Lanes run in series from one to four. Alternate effect modes can assign another effect to selected corners.")
assert y>45
c.showPage()
y=head(c,3,"Shape and movement")
y=sec(c,y,"Effects","POP and SKÄR shape low/high-pass accents. STUTT, KRASCH, KAM and TYST provide repeat, crush, comb and silence. TEJPSTOPP, BAKLÄNGES and FRYS alter time. Additional options include sweeps, pitch movement, phaser, flange, ring modulation, dub throw, formant, stereo whip and reverse tail.")
y=sec(c,y,"Organized chaos","Use KAOS to loosen hits or skip corners; DÉJÀ VU and LOOP keep a repeating chaos pattern across selected cycles, while FYLL and FRASFYLL create manual and phrase-based fills. STÖK, SVANS, HUGG, MJUK, OMKAST and BYGG control intensity, trails, hit duration, edge softness, beat rearrangement and phrase build.")
y=sec(c,y,"Kick and dynamics","KICK-SPÄRR protects detected kick positions from hits. PUMP ducks the effect against kick accents. BAS-SKYDD preserves the low band in mono at the chosen crossover; FÖLJ changes effect strength with incoming energy. REN/FET/ARG change filter character. Use moderate Mix and compare level-matched.")
y=sec(c,y,"Performance and scenes","Eight scenes store settings in the project; select SPARA then a slot to save, or click a slot to recall. Scene glide can interpolate settings over one, two or four bars. MIDI control can trigger lane hits and global gestures; the exact note table is on page 4.")
assert y>45
c.showPage()
y=head(c,4,"MIDI and troubleshooting")
y=sec(c,y,"MIDI note control (middle C = MIDI 60)","C1: brake. C#1: double spin. D1: freeze. D#1: fill. E1: reverse. F1: half speed. C2–D#2: trigger lanes 1–4 with velocity. C3–G3: recall scenes 1–8. Hold a note for the corresponding temporary gesture. MIDI OUT can send lane hits (C2–D#2, channel 1) to compatible hosts.")
y=sec(c,y,"If sound is unexpected","Check that the track contains audio and the plug-in has been activated if required. If no hit is audible, verify DAW transport, lane enable, hit condition, Mix and Depth. Lower output or Mix before comparing. If a valid plug-in is missing, verify the OS/format, exact installation folder and rescan settings.")
y=sec(c,y,"Compatibility and project recall","The plug-in IDs remain unchanged from earlier FRÄS versions. Version 1.2.2 standardizes vendor metadata to Phunkshunz Audio and displays the installed version and improves Swedish/English controls. Audio-engine source and licensing logic are unchanged from 1.2.0. Preserve a local copy of any earlier installer and back up your project before updating.")
y=sec(c,y,"Install safety","Do not disable operating-system security checks globally. Mac builds are ad-hoc signed and not notarized. Use only a verified official download. The installers make a backup of an existing same-format plug-in before placing the new package. Contact Phunkshunz Audio through phunkshunzaudio.se for help if your host has trouble.")
assert y>45
c.showPage();c.save()

def installer(osname,plug,ext,fmt):
    if osname=="OSX":
        sub={"VST3":"VST3","CLAP":"CLAP","AU":"Components"}[fmt]
        script=f'''#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
src="{plug}"
[ -d "$src" ] || {{ echo "Missing $src"; exit 1; }}
dest="$HOME/Library/Audio/Plug-Ins/{sub}"
backup="$HOME/Library/Application Support/Phunkshunz Audio/Plugin Backups/FRAS-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$dest"
temp="$(mktemp -d "$dest/.FRAS-install.XXXXXX")"
trap 'rm -rf "$temp"' EXIT
ditto "$src" "$temp/$src"
codesign --verify --deep --strict "$temp/$src"
if [ -e "$dest/$src" ]; then
  mkdir -p "$backup"
  mv "$dest/$src" "$backup/$src"
fi
if ! mv "$temp/$src" "$dest/$src"; then
  [ ! -e "$backup/$src" ] || mv "$backup/$src" "$dest/$src"
  exit 1
fi
echo "Installed $dest/$src. Rescan in the DAW."
'''
        return "installera.command",script,0o100755
    if osname=="LINUX":
        sub={"VST3":".vst3","CLAP":".clap"}[fmt]
        script=f'''#!/bin/sh
set -eu
cd "$(dirname "$0")"
src="{plug}"
[ -e "$src" ] || {{ echo "Missing $src"; exit 1; }}
dest="$HOME/{sub}"
backup="$HOME/.local/share/Phunkshunz Audio/Plugin Backups/FRAS-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$dest"
temp="$(mktemp -d "$dest/.FRAS-install.XXXXXX")"
trap 'rm -rf "$temp"' EXIT HUP INT TERM
cp -a "$src" "$temp/$src"
if [ -e "$dest/$src" ]; then
  mkdir -p "$backup"
  mv "$dest/$src" "$backup/$src"
fi
if ! mv "$temp/$src" "$dest/$src"; then
  [ ! -e "$backup/$src" ] || mv "$backup/$src" "$dest/$src"
  exit 1
fi
printf '%s\\n' "Installed $dest/$src. Rescan in the DAW."
'''
        return "installera.sh",script,0o100755
    sub={"VST3":"VST3","CLAP":"CLAP"}[fmt]
    script=f'''@echo off
setlocal
cd /d "%~dp0"
set "src={plug}"
set "dest=%CommonProgramFiles%\\{sub}"
set "backup=%LOCALAPPDATA%\\Phunkshunz Audio\\Plugin Backups\\FRAS-%RANDOM%-%RANDOM%"
set "stage=%dest%\\.FRAS-install-%RANDOM%-%RANDOM%"
if not exist "%src%" goto fail
if not exist "%dest%" mkdir "%dest%" || goto fail
mkdir "%stage%" || goto fail
if exist "%src%\\" (
  robocopy "%src%" "%stage%\\%src%" /E /COPY:DAT /R:1 /W:1 >nul
  if errorlevel 8 goto fail
) else (
  copy /Y "%src%" "%stage%\\%src%" >nul || goto fail
)
if exist "%dest%\\%src%" (
  mkdir "%backup%" || goto fail
  move "%dest%\\%src%" "%backup%\\%src%" >nul || goto fail
)
move "%stage%\\%src%" "%dest%\\%src%" >nul || goto rollback
rmdir "%stage%"
echo Installed "%dest%\\%src%". Rescan in your DAW.
pause
exit /b 0
:rollback
if exist "%backup%\\%src%" move "%backup%\\%src%" "%dest%\\%src%"
:fail
echo Install failed. Close the DAW; run as administrator if the destination needs permission.
echo No existing plug-in was deliberately deleted. If present, a backup is at "%backup%".
pause
exit /b 1
'''
    return "installera.bat",script.replace("\n","\r\n"),0o100644

def info(z, name, data, mode=0o100644):
    i=zipfile.ZipInfo(name);i.create_system=3;i.external_attr=mode<<16;i.compress_type=zipfile.ZIP_DEFLATED
    z.writestr(i,data)
for osname,fmts in FORMATS.items():
    srcpath=IN/f"{NAME}_{osname}_{VERSION}.zip"
    with zipfile.ZipFile(srcpath) as source:
        assert source.testzip() is None
        roots={p.split("/")[0] for p in source.namelist()}
        assert len(roots)==1,roots
        root=roots.pop()
        for fmt,ext in fmts.items():
            plug=f"{NAME}{ext}"
            full=root+"/"+plug
            picked=[i for i in source.infolist() if i.filename==full or i.filename.startswith(full+"/")]
            assert picked, (osname,fmt)
            data=[(i,source.read(i)) for i in picked]
            if fmt=="VST3":
                module=next(d.decode("utf-8") for i,d in data if i.filename.endswith("/moduleinfo.json"))
                assert set(re.findall(r'"CID"\s*:\s*"([A-F0-9]+)"',module))==EXPECTED_CIDS
                assert set(re.findall(r'"Vendor"\s*:\s*"([^"]+)"',module))=={VENDOR}
                assert set(re.findall(r'"Version"\s*:\s*"([^"]+)"',module))=={VERSION}
            if osname=="OSX":
                plist=plistlib.loads(next(d for i,d in data if i.filename.endswith("/Info.plist")))
                assert plist["CFBundleIdentifier"]=="com.phunkshunz.fras" and plist["CFBundleShortVersionString"]==VERSION
                if fmt=="AU":
                    au=plist["AudioComponents"][0]
                    assert au["manufacturer"]=="Phnk" and au["subtype"]=="Fras" and au["name"]==VENDOR+": FRAS",au
                payload=next(d for i,d in data if "/Contents/MacOS/" in i.filename and not i.is_dir())
            elif fmt=="VST3":
                payload=next(d for i,d in data if i.filename.endswith(".so" if osname=="LINUX" else ".vst3") and not i.is_dir())
            else:
                payload=next(d for i,d in data if i.filename==full)
            if fmt=="CLAP":
                assert b"com.phunkshunz.fras" in payload and VENDOR.encode() in payload
            folder=f"{NAME}_{osname}_{fmt}_{VERSION}"
            p=OUT/f"{folder}.zip"
            installer_name, script, mode=installer(osname,plug,ext,fmt)
            location={"OSX":"~/Library/Audio/Plug-Ins/"+{"VST3":"VST3","CLAP":"CLAP","AU":"Components"}[fmt],
                      "WIN":"C:\\Program Files\\Common Files\\"+fmt,
                      "LINUX":"~/."+fmt.lower()}[osname]
            readme=f"""{NAME} {VERSION} | {VENDOR}
{osname} / {fmt}
Close your DAW and extract the entire folder.
Run {installer_name} (Windows: administrator only if needed; macOS/Linux: terminal may be used).
Or copy only {plug} to: {location}
Restart your DAW or rescan plug-ins. Use your existing authorized license key if prompted.
Mac builds: universal Intel/Apple Silicon, macOS 11+, ad-hoc signed, not notarized.
Windows/Linux builds: x64. Install only the formats you need.
Do not globally disable operating-system security checks.
Read the included English manual. Product support: https://phunkshunzaudio.se
"""
            with zipfile.ZipFile(p,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as out:
                for i,d in data:
                    new=copy.copy(i);new.filename=folder+i.filename[len(root):]
                    out.writestr(new,d)
                info(out,f"{folder}/{installer_name}",script.encode(),mode)
                info(out,f"{folder}/README.txt",readme.encode())
                info(out,f"{folder}/FRAS_USER_MANUAL.pdf",manual_path.read_bytes())
            with zipfile.ZipFile(p) as out:
                assert out.testzip() is None
                assert {x.split("/")[0] for x in out.namelist()}=={folder}
                for i,d in data:
                    assert out.read(folder+i.filename[len(root):])==d
                assert not any(n.lower().endswith(".zip") for n in out.namelist())
            assert p.stat().st_size<=95_000_000
            summary.append({"file":p.name,"size":p.stat().st_size,"sha256":sha(p.read_bytes()),"plugin_payload_sha256":sha(payload),"source_native_zip_sha256":sha(srcpath.read_bytes()),"format":fmt,"os":osname})
assert len(summary)==7
(OUT/"QA_PACKAGE.json").write_text(json.dumps({"version":VERSION,"vendor":VENDOR,"source":"native CI artifacts from same commit","ui":"native English/Swedish editor snapshots; localized control and parameter-state tests","limits":"No real DAW listening or notarization claimed","verified":{"VST3_CIDs":sorted(EXPECTED_CIDS),"AU":"Phnk/Fras","CLAP_ID":"com.phunkshunz.fras","ZIP_CRC":True,"plugin_bytes_unchanged":True},"files":summary},indent=2))
title="FRÄS — geometric rhythm effects"
description="Turn incoming audio into syncopated accents with four independently rotating polygon lanes. Every corner triggers an effect; shape counts, rotation, spin, hit conditions, repeatable chaos, fills and kick protection give you precise control over evolving grooves. Use restrained filtering or repeat, comb, crush, delay and time-based transformations. Eight scenes and MIDI performance controls keep the effect playable. Includes English manual and individually packaged native plug-in formats."
web=f"""# {title}\n\n{description}\n\n## Compatibility\nmacOS universal Intel / Apple Silicon (VST3, CLAP, AU), Windows x64 (VST3, CLAP), Linux x64 (VST3, CLAP). Mac version is ad-hoc signed, not notarized. Valid license required for the full version.\n\n## Version {VERSION}\nVendor metadata standardized, version visible, and Swedish/English control labels verified; existing effect engine and plugin identity preserved. Native build and package checks completed; DAW listening checks remain separate.\n"""
payhip=f"""{title}\n\n{description}\n\nVersion {VERSION}\nSeparate ZIPs for each supported OS and format. No need to install every format. Extract the whole zip and follow the enclosed README and English manual.\nLicense key delivered through the existing purchase process. No license keys are included in the packages.\nMac: Intel/Apple Silicon, macOS 11+, ad-hoc signed, not notarized. Windows/Linux: x64.\n"""
with zipfile.ZipFile(OUT/f"{NAME}_{VERSION}_ALL_FORMATS.zip","w",zipfile.ZIP_STORED) as allz:
    for s in summary: allz.write(OUT/s["file"],s["file"])
    allz.write(manual_path,manual_path.name)
    allz.write(OUT/"QA_PACKAGE.json","QA_PACKAGE.json")
    allz.write(PANEL,"PAYHIP/FRAS_1.2.2_ACTUAL_UI_EN.png")
    allz.write(PANEL_SV,"PAYHIP/FRAS_1.2.2_ACTUAL_UI_SV.png")
    allz.write(PANEL,"WEBB/FRAS_1.2.2_ACTUAL_UI_EN.png")
    allz.write(PANEL_SV,"WEBB/FRAS_1.2.2_ACTUAL_UI_SV.png")
    allz.writestr("PAYHIP/PRODUCT_DESCRIPTION.txt",payhip.encode())
    allz.writestr("WEBB/PRODUCT_DESCRIPTION.md",web.encode())
    allz.writestr("README.txt",("Owner bundle: seven independent customer packages, English manual and PAYHIP/WEBB materials.\nNo license keys are included. Upload the individual customer ZIPs to Payhip, not the owner bundle.\n"+VERSION+"\n").encode())
    allz.write(LOGO,"WEBB/PHUNKSHUNZ_AUDIO_LOGO.png")
with zipfile.ZipFile(OUT/f"{NAME}_{VERSION}_ALL_FORMATS.zip") as allz:
    assert allz.testzip() is None
    assert len([n for n in allz.namelist() if n.endswith(".zip")])==7
print(json.dumps(summary,indent=2))
