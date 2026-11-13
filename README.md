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
- **Effekt:** POP (resonant lowpass som smäller), SKÄR (highpass-hugg), STUTT (hackar och upprepar), KRASCH (bitkross), KAM (metalliskt kamfilter), TYST (hål i ljudet), TEJPSTOPP (bandet bromsar in), BAKLÄNGES (senaste biten baklänges) och FRYS (ett litet korn fryses till en ton).
- **Villkor:** när formen får hugga. ALLTID, 1:2 och 2:2 (varannat varv), 1:4 till 4:4 (ett varv av fyra), FYLL, EJ FYLL och GRANNE (bara när formen ovanför nyss huggit, så att formerna svarar varandra).
- **Hörn:** antal hugg per varv, 1 till 16.
- **Vrid:** flyttar alla hugg. Två likadana former med olika vridning blir call and response.
- **Snurr:** formen roterar av sig själv. Grooven förändras långsamt över tid.
- **Djup, Ton, Längd:** hur hårt, vilken färg (cutoff, bitlängd, tonhöjd, krossgrad) och hur länge hugget håller.
- Formerna ligger i serie: form 1 → 2 → 3 → 4.
- Tärningen slumpar formen.

### Organiserat kaos
- **DÉJÀ VU och LOOP:** låser kaoset i en loop på 1–16 varv. På 100 % kommer exakt samma stök tillbaka varje loop, så det blir en groove. På 0 % är det nytt varje varv. Däremellan byts ett hörn här och där ut, så att loopen långsamt muterar.
- **FYLL:** mer kaos, och former med villkoret FYLL vaknar. Mappa knappen till en MIDI-kontroll för live-fills.
- **FRASFYLL:** slår på FYLL automatiskt sista takten i var 2:a, 4:e, 8:e eller 16:e takt.

### Kicken styr
- FRÄS lyssnar efter kicken och lär sig var i takten den slår. Det syns på **KICK**-raden i remsan.
- **KICK-SPÄRR:** inga hugg där kicken slår. Kicken går igenom helt torr och stöket hamnar runt den.
- **PUMP:** effekten duckar mot kicken och släpper på en sextondel.

### SCENER
- Raden ovanför hjulet har 8 scener. Tryck **SPARA** och sedan en siffra för att spara läget där.
- Klicka på en siffra för att hämta scenen. Mix, Ut och FYLL rörs inte, så nivån hoppar aldrig.
- Scenerna sparas i ditt Bitwig-projekt.

### Spela FRÄS med MIDI
Skicka noter till FRÄS, till exempel med ett MIDI-klipp på samma spår eller med Bitwigs Note Receiver. Noterna gäller där mitten-C (60) heter C3, som i Bitwig och Ableton.

| Not | Vad händer |
|---|---|
| C1 | **BROMS**: hela utgången bromsar in som ett band som stannar |
| C#1 | **RUSA**: formerna snurrar dubbelt så fort, för build-ups |
| D1 | **FRYS**: utgången fryser till en ton |
| D#1 | **FYLL** så länge tangenten hålls |
| E1 | **BAKÅT**: senaste taktslaget spelas baklänges |
| F1 | **HALVA**: formerna snurrar halvt så fort |
| C2–D#2 | Hugger form 1–4 direkt. Anslaget styr hur hårt |
| C3–G3 | Hämtar scen 1–8 |

Gesterna gäller så länge tangenten hålls. Släpp den, så är FRÄS tillbaka i takt.

### Globalt
- **LINJÄR:** ett hugg åt gången. Ett nytt hugg tystar de andra, som linjärt trumspel. Studsigt och funkigt.
- **SVÄNG:** vartannat hugg släpar, som ghost notes.
- **KAOS:** hörnen hoppar lite och hugg faller bort. Nytt varje varv, men samma sak varje gång du spelar från samma ställe.
- **MAKRO:** en stor ratt för allt. Längst ner lugnt, uppåt mer djup och resonans, över 60 % kommer kaoset in.
- **ALLT:** slumpar ett helt nytt läge. **Mix** och **Ut** uppe till höger.

### Nytt i 1.0: STÖK-panelen

FRÄS ska kunna stöka runt roligt, inte bara låta glitchigt. Allt nytt står i viloläge från början, så gamla låtar låter exakt som förut.

- **STÖK** – under mitten: färre och längre hugg som hinner låta. Över mitten: mer kaos och kortare hugg.
- **SVANS** – effekterna klingar ut i ett mörkt eko efter hugget i stället för att klippas av.
- **HUGG: x2 / x4 / x8** – långa hugg som får klinga klart.
- **MJUK** – mjukare kanter, huggen tonar in och ut.
- **OMKAST** – byter sextondelar mot andra ur takten, i takt: BYT, EKO, HOPP eller SLUMP.
- **BYGG** – frasbygge: lugnt i början av frasen, mer stök mot slutet.
- Tre nya effekter som rör sig under hugget: **SVEP** (filtersvep), **STIG** (tonhöjden glider till ett intervall), **FAS** (phaser).
- 12 nya lägen i **GROOVE**.

### Nytt i 0.5

**Sju nya effekter:** FLÄNS (jetsvep), RING (ringmodulator), DUB-KAST (bara hugget kastas in i ett pingpong-eko), SKIFT (hugget hoppar i tonhöjd), FORMANT (ljudet pratar a-e-o), PISK (ljudet piskas från sida till sida) och OMVÄND SVANS (det som nyss lät spelas baklänges genom ett rum och sväller upp).

**Effekt per hörn:** under varje form väljer du HÖRN (varannat, sista eller slump) och en effekt 2. Då hugger samma form med två olika effekter, till exempel POP på hörn 1 och DUB-KAST på det sista.

**BAS-SKYDD:** allt under 80, 120 eller 180 Hz går orört förbi effekterna, i mono. Kick och sub står kvar tajta hur mycket du än fräser.

**FILTER: REN / FET / ARG:** karaktären på POP och SKÄR. FET är varm och rund, ARG har skrikig resonans.

**TONART:** KAM och RING stäms i låtens tonart (naturlig moll). En hållen MIDI-ton från C4 och uppåt byter tonart live.

**FÖLJ:** huggen slår hårdare där ljudet slår och svagare i dalarna. FULL hugger inte alls i tystnad.

**SCEN: GLID:** byter du scen glider rattarna över till den nya under 1, 2 eller 4 takter i stället för att hoppa.

**MIDI UT:** varje hugg skickas ut som en not på kanal 1 (C2 = form 1 till D#2 = form 4), så att FRÄS kan trigga trummor eller BETONG i samma rytm.

**Ljudkvalitet:** tejpstoppet låter som ett riktigt band (diskanten försvinner när farten sjunker, och motorn svajar lite), STUTT, BAKLÄNGES och FRYS har mjukare kanter som låter lika i alla samplingsfrekvenser, och utgångens mättning är anti-aliasad.

### Presets
34 lägen i sex kategorier: FUNK, STÖK, LINJÄRT, FABRIK, DÉJÀ VU och KICKEN STYR.

Klicka på FRÄS-loggan för att läsa om Docklands, båtvarvet där allt började.

## Bygga själv

Pluginet byggs automatiskt av GitHub Actions och läggs upp som release. Mac-versionen är universell för Intel och Apple Silicon och kräver macOS 11 Big Sur eller nyare.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```
