# EHOMUNIZAM – Magnetic Drum Echo (v1.0)

VST3 / AU plugin: emulacija magnetnog bubnja sa jednom glavom za snimanje i četiri
glave za reprodukciju na zajedničkom virtuelnom bubnju, sa magnetnim modelom,
mehanikom, DRUM SHAKE-om, feedback matricom, tempo sync-om, MIDI-jem, presetima i RANDOM-om.
Tehnička dokumentacija: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

> **Status v1.0:** kompajlirano i testirano na **Windowsu** (Visual Studio 2026, MSVC 19.52,
> GitHub Actions) i na Linuxu. Engine testovi i 110 host dokaza prolaze na obje platforme,
> a pluginval prolazi na strictness 10
> ([izvještaj](docs/VERIFICATION_REPORT.md)).
> Gotov Windows paket (VST3 + Standalone + izvještaji):
> [Releases → windows-build](https://github.com/Kowloyd/ehomunizam/releases/tag/windows-build).
> Svaki push na `main` ga automatski ponovo builda i testira.

## Šta plugin radi

**DRUM (glavna stranica)**
- Bubanj sa živim prikazom rotacije i glava; DRUM SHAKE ga vidljivo trese
- 4 glave: ON, VU instrument, Time, Level, Pan, Feedback (synced glava pokazuje podjelu, npr. „SYNC 1/8 D“)
- Feedback Master, Vintage / Experimental, lampica LOOP LIMIT, izlazni VU

**HEADS**
- Po glavi: Sync (Free, 1/1–1/32, sa tačkom, triola), Route (kroz čiji feedback put ide feedback),
  Pitch (±12 polutonova), Low Cut, High Cut, Mod (dubina wow/flutter/drift), X-Feed (cross-feedback)
- Loop: FB Tone, FB Drive, FREEZE, REVERSE
- Tempo: interni tempo, izvor (Host / Internal / MIDI Clock), TAP

**MAGNETIC**
- Drive, Saturation, Hysteresis, Degradation, Noise, Wear (New / Aged / Worn)
- Wow, Flutter, Drift, Mechanical Noise
- Oversampling (Off / 2x / 4x), Output Limiter (−1 dBFS) sa prikazom smanjenja nivoa

**SHAKE / MIDI**
- DRUM SHAKE: Intensity, Speed, Chaos, Duration, Recovery, Response, Mode (Momentary / Toggle /
  One-Shot), Retrigger, MIDI Sensitivity, MIDI okidač (LEARN)
- RANDOM lockovi (Head 1–4, Drum, Mechanics, Feedback, Shake, Master), seed i istorija, MIDI okidač (LEARN)
- MIDI Out: Echo Notes / Shake Notes / MIDI Clock

**Uvijek vidljivo:** preset bar (100 fabričkih), USER (20 slotova), MIDI i SYNC lampice,
tempo koji se koristi, Input, Output, Dry/Wet, Width, **RANDOM** (+ mod, ◀ ▶, UNDO), **DRUM SHAKE**.

### Kratko uputstvo
- **MIDI Learn:** desni klik na bilo koji knob → *MIDI Learn* → pomjeri kontroler.
  *Forget* briše dodjelu.
- **DRUM SHAKE preko MIDI-ja:** po defaultu nota C1 (36). Promjena: SHAKE / MIDI → LEARN.
- **RANDOM preko MIDI-ja:** po defaultu nota C#1 (37). Iz automacije: parametar *Random*
  (svaka promjena 0 → 1 okida).
- **Tempo:** Host = tempo iz DAW-a; ako ga DAW ne šalje, koristi se interni. TAP prebacuje na Internal.
- **Korisnički preseti:** USER → Load / Save / Rename / Clear. Fajl:
  `%APPDATA%\EHOMUNIZAM\UserPresets.xml`.
- **FREEZE:** glava za snimanje se gasi; bubanj se okreće i ponavlja ono što je na njemu.
  Dužina petlje = obim bubnja (≈ 5.5 s).

## Build na Windowsu (Visual Studio Community 2026)

Potrebno: **Visual Studio Community 2026** (workload *Desktop development with C++*) i
**Git**. CMake pri prvoj konfiguraciji sam preuzima JUCE 8.0.14.

```powershell
cd C:\Dev\ehomunizam
cmake --preset vs2026-hosttest
cmake --build --preset vs2026-hosttest-release
```
ili u Visual Studiju: **File → Open → Folder…**, konfiguracija *Visual Studio 2026 (x64) + host test*,
**Build All**.

Rezultat:
```
build\vs2026-hosttest\Ehomunizam_artefacts\Release\VST3\EHOMUNIZAM.vst3
build\vs2026-hosttest\Ehomunizam_artefacts\Release\Standalone\EHOMUNIZAM.exe
build\vs2026-hosttest\Release\EhoEngineTests.exe
build\vs2026-hosttest\EhoHostTest_artefacts\Release\EhoHostTest.exe
```
Instalacija: kopiraj folder `EHOMUNIZAM.vst3` u `C:\Program Files\Common Files\VST3\`.

## Testovi

```powershell
build\vs2026-hosttest\Release\EhoEngineTests.exe
build\vs2026-hosttest\EhoHostTest_artefacts\Release\EhoHostTest.exe build\vs2026-hosttest\Ehomunizam_artefacts\Release\VST3\EHOMUNIZAM.vst3 test-output
```
`EhoHostTest` učitava gotov VST3 kao DAW i za svaki parametar dokazuje lanac
GUI → parametar → DAW → DSP → zvuk, kao i obrnuti smjer. Provjerava i DRUM SHAKE
(dugme i MIDI), MIDI Learn, MIDI izlaz, tempo sync, FREEZE, kompenzaciju oversamplinga,
RANDOM (lockovi, undo, seed), korisničke presete i svih 100 preseta.
U `test-output` piše `VERIFICATION_REPORT.md` i PNG snimke sve 4 stranice.
Tvoj stvarni fajl sa korisničkim presetima test sačuva prije i vrati poslije.

pluginval: `pluginval.exe --strictness-level 10 --validate-in-process <putanja>\EHOMUNIZAM.vst3`

## Checklista u DAW-u

1. Četiri eha na 75/150/225/300 ms; Time knob klizi bez klikova; Drum Speed savija pitch.
2. MAGNETIC: Saturation/Hysteresis/Drive mijenjaju boju; Wear WORN dodaje šum, nestabilnost i ispadanja signala.
3. DRUM SHAKE (dugme i nota C1): pitch se savija, glave preskaču i ponavljaju, bez klikova; sve se smiri tokom Recovery.
4. HEADS: Sync 1/8 prati tempo DAW-a; Pitch +12 na jednoj glavi; REVERSE; FREEZE drži petlju.
5. Experimental + visok feedback: samooscilacija ostaje ispod 0 dBFS (limiter).
6. RANDOM u svakom modu; zaključaj Head 1 → Head 1 se ne mijenja; UNDO vraća prethodno stanje.
7. USER: snimi u slot, zatvori projekat, otvori novi → učitaj → isto.
8. MIDI Learn na Dry/Wet sa kontrolerom; MIDI Out Echo Notes na MIDI track (Reaper/Cubase/Bitwig).
9. Snimi projekat, zatvori, otvori: sve isto (i MIDI mapiranje, i lockovi).

## Napomene

- `PLUGIN_MANUFACTURER_CODE` (`Ehmz`) i `PLUGIN_CODE` (`Mde1`) promijeni **prije** prve javne verzije.
- VST3 verzija ima 2080 skrivenih „MIDI CC“ parametara. JUCE ih dodaje da bi MIDI CC radio u VST3.
- MIDI izlaz iz audio efekta ne podržavaju svi DAW-ovi: Logic i Ableton su ograničeni,
  a Reaper, Bitwig i Cubase rade.
- Nova instanca plugina se otvara sa presetom 001 *Classic Echorec*.
- v0.2 sesije se otvaraju u v1.0. Novi parametri tada dobijaju svoje defaultne vrijednosti,
  pa zvuk nije identičan.
