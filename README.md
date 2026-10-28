# FRÄS

Geometrisk filtermaskin för techno och funk, som VST3 och AU för macOS och VST3 för Windows. Ett plugin från **MASKINHALLEN** av Phunkshunz AUDIO.

![FRÄS](ui.png)

Takten är en cirkel. I cirkeln snurrar upp till fyra former. Varje hörn som passerar hugger i ljudet med formens effekt. En femhörning ger fem hugg per takt, en sjuhörning sju. Lägg dem på varandra så får du polyrytmik och studsiga, skeva grooves utan att programmera ett enda steg.

## Ladda ner

Ladda ner den senaste versionen här:

- Mac: https://github.com/phunkshunz/Fras-VSTi/releases/latest/download/FRAS-macOS.zip
- Windows: https://github.com/phunkshunz/Fras-VSTi/releases/latest/download/FRAS-Windows.zip

Ladda inte ner via den gröna knappen **Code**. Den ger bara källkoden, inte pluginet.

Filerna heter FRAS (utan Ä) så att de funkar på alla datorer. I pluginet står det FRÄS.

## Installera på Mac

Dubbelklicka på zip-filen i Hämtade filer. Öppna sedan Terminal och kör:

```
bash ~/Downloads/FRAS/installera.command
```

Starta om Bitwig, eller tryck **Rescan** under Settings › Locations › Plug-ins. Sök på FRAS bland effekterna.

## Installera på Windows

Högerklicka på zip-filen och välj **Extrahera alla**. Dubbelklicka på **installera.bat** i mappen.

## Så funkar den

### Hjulet
- Ett varv runt hjulet = en takt (eller 1/2, 2 eller 4 takter, välj under **Takt**).
- Det vita ljuset är spelhuvudet. När det passerar ett hörn hugger formen.
- Ihåliga hörn är hugg som **Kaos** hoppar över just det här varvet.
- Remsan under hjulet visar samma sak som ett trumprogram, 32 rutor per varv.

### En form (FORM 1–4)
- **Effekt:** POP (resonant lowpass som smäller), SKÄR (highpass-hugg), STUTT (hackar och upprepar), KRASCH (bitkross), KAM (metalliskt kamfilter) och TYST (hål i ljudet).
- **Hörn:** antal hugg per varv, 1 till 16.
- **Vrid:** flyttar alla hugg. Två likadana former med olika vridning blir call and response.
- **Snurr:** formen roterar av sig själv. Grooven förändras långsamt över tid.
- **Djup, Ton, Längd:** hur hårt, vilken färg (cutoff, bitlängd, tonhöjd, krossgrad) och hur länge hugget håller.
- Formerna ligger i serie: form 1 → 2 → 3 → 4.
- Tärningen slumpar formen.

### Globalt
- **LINJÄR:** ett hugg åt gången. Ett nytt hugg tystar de andra, som linjärt trumspel. Studsigt och funkigt.
- **SVÄNG:** vartannat hugg släpar, som ghost notes.
- **KAOS:** hörnen hoppar lite och hugg faller bort. Nytt varje varv, men samma sak varje gång du spelar från samma ställe.
- **MAKRO:** en stor ratt för allt. Längst ner lugnt, uppåt mer djup och resonans, över 60 % kommer kaoset in.
- **ALLT:** slumpar ett helt nytt läge. **Mix** och **Ut** uppe till höger.

### Presets
24 lägen i fyra kategorier: FUNK, STÖK, LINJÄRT och FABRIK.

Klicka på FRÄS-loggan för att läsa om Docklands, båtvarvet där allt började.

## Bygga själv

Pluginet byggs automatiskt av GitHub Actions och läggs upp som release. Mac-versionen är universell för Intel och Apple Silicon och kräver macOS 11 Big Sur eller nyare.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```
