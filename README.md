# EHOMUNIZAM – Magnetic Drum Echo (v0.2)

VST3 / AU plugin: emulacija magnetnog bubnja sa jednom glavom za snimanje i
četiri glave za reprodukciju na zajedničkom virtuelnom bubnju.
Arhitektura i plan faza: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Novo u v0.2

- Novi GUI u stilu vintage mjernog pulta: bronzane ploče, okvir od lima, natpisna pločica,
  VU instrumenti (4 glave + izlaz), knobovi u stilu analognih sintisajzera,
  ravnomjerno raspoređene skale, ćilibarne lampice, prekidač Vintage/Experimental, lampica LOOP LIMIT
- 100 fabričkih preseta u 6 kategorija, preset browser (◀ ▶ i meni), lista programa u DAW-u
- Automatski dokaz povezanosti svih kontrola i provjera svih preseta → `docs/VERIFICATION_REPORT.md`
- Popravke: ukucana vrijednost sada šalje begin/end gesture DAW-u; DAW vidi promjenu
  preseta; lampica petlje svijetli i tokom samooscilacije

## Šta radi (Faza 1)

- Zajednički magnetni bubanj (kružni buffer), jedna glava za snimanje, 4 glave za reprodukciju
- Po glavi: Time (1–2000 ms), Level, Pan, Feedback, ON
- Drum Speed (50–200 %): pomjera sve glave zajedno, uz prirodan pitch bend
- Feedback sa zaštitom: Vintage (sigurno, ≤ 95 %) / Experimental (kontrolisana samooscilacija)
- Input, Output, Dry/Wet, Stereo Width
- Anthracite 3U GUI, S / M / L i slobodno skaliranje, živi prikaz bubnja
- Svi parametri se mogu automatizovati; stanje se čuva u sesiji

## Build na Windowsu (Visual Studio Community 2026)

Potrebno:
1. **Visual Studio Community 2026** sa workload-om *Desktop development with C++*
   (uključuje MSVC v145 i CMake koji podržava VS 2026).
2. **Git** (https://git-scm.com). CMake preko njega sam preuzima JUCE 8.0.14
   pri prvoj konfiguraciji (potreban internet, ~5 min).
   Ako već imaš JUCE, stavi ga u folder `JUCE` pored `CMakeLists.txt`
   ili konfiguriši sa `-DEHO_JUCE_DIR=C:/put/do/JUCE`.

### Varijanta A – iz Visual Studia
1. Raspakuj projekat, npr. u `C:\Dev\EHOMUNIZAM` (kratka putanja, bez razmaka).
2. Visual Studio → **File → Open → Folder…** → izaberi `EHOMUNIZAM`.
3. Gore u traci izaberi konfiguraciju **Visual Studio 2026 (x64)**.
4. Sačekaj da se završi *CMake generation* (prvi put preuzima JUCE).
5. **Build → Build All**.

### Varijanta B – komandna linija (Developer PowerShell for VS 2026)
```powershell
cd C:\Dev\EHOMUNIZAM
cmake --preset vs2026
cmake --build --preset vs2026-release
ctest --preset vs2026-release
```

### Rezultat
```
build\vs2026\Ehomunizam_artefacts\Release\VST3\EHOMUNIZAM.vst3      ← plugin
build\vs2026\Ehomunizam_artefacts\Release\Standalone\EHOMUNIZAM.exe ← samostalna aplikacija za brzi test
build\vs2026\Release\EhoEngineTests.exe                             ← DSP testovi
```

Instalacija: kopiraj cijeli folder `EHOMUNIZAM.vst3` u
`C:\Program Files\Common Files\VST3\` (traži administratorska prava),
pa u DAW-u pokreni ponovno skeniranje pluginova.
Automatsko kopiranje: konfiguriši sa `-DEHO_COPY_PLUGIN=ON` i pokreni Visual Studio kao administrator.

## Testovi

| Test | Kako | Šta provjerava |
|---|---|---|
| `EhoEngineTests` | `ctest` | tačnost kašnjenja 44.1–192 kHz, interpolacija, 4 glave, brzina bubnja, feedback, stabilnost, klikovi pri automaciji, mono/stereo, CPU |
| `EhoHostTest` | preset `vs2026-hosttest`, pa `EhoHostTest.exe <putanja do EHOMUNIZAM.vst3> <folder za izvještaj>` | učitava gotov VST3 kao DAW (parametri, layouti, eho, stres-automacija, sample rate-ovi, vraćanje stanja, lista programa); renderuje GUI u PNG; dokazuje povezanost svih kontrola i provjerava svih 100 preseta; piše `VERIFICATION_REPORT.md` |

### pluginval (preporučeno poslije svakog builda)
Preuzmi sa https://github.com/Tracktion/pluginval/releases i pokreni:
```powershell
pluginval.exe --strictness-level 10 --validate-in-process "build\vs2026\Ehomunizam_artefacts\Release\VST3\EHOMUNIZAM.vst3"
```

## Provjera Faze 1 u DAW-u (checklista)

1. Plugin se pojavljuje kao **EHOMUNIZAM** (kategorija Fx / Delay).
2. Na snare ili vokalu: četiri eha na 75/150/225/300 ms, raširena po stereu.
3. Okretanje **Time** knoba daje glatki pitch-glide, bez klikova.
4. **Drum Speed** pomjera sve glave zajedno, uz pitch bend dok se mijenja.
5. **Experimental** + Feedback Master 100 % + Head 1 Feedback 100 %: samooscilacija ostaje ograničena.
6. Automatizuj nekoliko parametara, sačuvaj projekat, zatvori ga i otvori ponovo: sve mora biti isto.
7. Promijeni veličinu (S / M / L i ugao prozora): GUI ostaje oštar i proporcionalan.
8. Mono kanal → plugin radi mono→mono ili mono→stereo.

Pošalji mi rezultat svake tačke i tačan tekst grešaka ako ih bude.

## Napomene

- `PLUGIN_MANUFACTURER_CODE` (`Ehmz`) i `PLUGIN_CODE` (`Mde1`) u `CMakeLists.txt`
  identifikuju plugin u svakoj sesiji. Promijeni ih **prije** prve javne verzije, nikad poslije.
- Kad je MIDI ulaz uključen, VST3 verzija dobija 2080 skrivenih „MIDI CC“ parametara.
  JUCE ih dodaje da bi MIDI CC radio u VST3 (biće potrebni za MIDI Learn u Fazi 5). DAW-ovi ih obično ne prikazuju.
