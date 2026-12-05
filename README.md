# ACNA LEXICON

**Corpus-based concatenative resynthesis instrument.**

LEXICON analyses a folder of short sounds into a corpus of blocks, describes each block with an MFCC + spectral vector, and resynthesises a live target by selecting and stitching the closest blocks. It is a DAW-native implementation of the concatenative-synthesis idea, not a port of an existing application.

![ACNA LEXICON](docs/images/ui.png)

---

## What it does

- Load a folder of WAV/AIFF/FLAC/OGG/MP3 files; analysis runs on a background thread and reports progress in the UI.
- The corpus is segmented into 2048-sample blocks at 50% overlap.
- Each block is described by:
  - 13 MFCC coefficients,
  - spectral centroid,
  - spectral flatness,
  - 85% rolloff,
  - RMS loudness,
  - zero-crossing rate.
- The live target is analysed in the same block size.
- Each target block selects the closest corpus block using a weighted normalised distance.
- Selected blocks are overlap-added with a configurable crossfade.
- A k-NN similarity graph provides a synaptic walk: after the first match, search continues through connected blocks plus a small random probe set.
- Novelty can pick from the best few candidates instead of always taking the nearest.
- Tone and output trim condition the result.
- MIDI note-on triggers a block directly; note number maps across the corpus.
- Corpus packs (`.acnalex`) save the analysed blocks and can be reloaded without the original files.
- Packs analysed at a different sample rate are rejected with an explicit message rather than silently pitch-shifted.

The first run builds a small synthetic demo corpus so the plug-in makes sound immediately. **LOAD CORPUS** replaces it with your own folder.

## Controls

| Control | Meaning |
|---|---|
| MATCH / MIX | Dry input vs corpus resynthesis |
| NOVELTY | 0 = nearest match, 1 = choose from the top candidates |
| CROSSFADE | Block edge fade in milliseconds |
| TONE | Output low-pass, dark to open |
| TARGET | Analyse the main input or the sidechain input |
| OUTPUT | Output trim |
| MIDI | Note-on triggers a block for playable corpus audition |

`Ctrl+Shift+T` switches Light / Dark / Technical.

## Interface

LEXICON uses the ACNA hardware component kit. Panels, inset wells, knobs,
buttons and value readouts are modelled and rendered in Blender, then
composited by the plug-in instead of being drawn as flat vector shapes. The kit
ships in Dark, Light and Technical variants, so switching the environment
changes the metal, glass and readout treatment together.

The Blender scene, renderer and packer live in `_tools/ui_kit/`. LEXICON is the
pilot product; the same components are shared with the rest of the suite.

## Corpus packs

**SAVE PACK** writes the current analysis to a `.acnalex` file: descriptors, audio blocks, source name and analysis sample rate. **LOAD PACK** restores it instantly and remembers the pack path with the plug-in state.

If the host session runs at a different sample rate from the pack, LEXICON refuses the pack and asks for a rebuild in the current session. This keeps the block timing and pitch honest.

## Build

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target ACNA_LEXICON ACNA_LEXICON_Standalone ACNA_LEXICON_SMOKE
```

The smoke test builds the demo corpus, renders audio and checks for matches and non-silent output:

```powershell
build\ACNA_LEXICON_SMOKE_artefacts\Release\ACNA_LEXICON_SMOKE.exe
```

## Design provenance

This is a clean-room scaffold built from published concatenative-synthesis literature and general MFCC practice. No Samplebrain source code, assets, names or demo material are used.

References:

- D. Schwarz, G. Beller, B. Verbrugghe, S. Britton, "Real-Time Corpus-Based Concatenative Synthesis with CataRT", ICMC 2006.
- D. Schwarz, "Concatenative Sound Synthesis: An Overview", Journal of New Music Research, 2006.
- S. B. Davis, P. Mermelstein, "Comparison of Parametric Representations for Monosyllabic Word Recognition", IEEE ASSP, 1980.
- L. Rabiner, R. Schafer, *Theory and Applications of Digital Speech Processing*, 2010 (MFCC / mel-filterbank background).
- Samplebrain by Then Try This (GPL-2.0-or-later) is acknowledged as prior art for the *concept* of block-based corpus matching. No GPL code is linked or copied.

## Current scope

Working prototype:

- asynchronous corpus analysis with progress and cancellation when a new load starts;
- full nearest-neighbour search for the first block, then k-NN graph walking;
- input or sidechain target analysis (sidechain requires a host that exposes it);
- MIDI note-on triggering across the corpus;
- `.acnalex` pack save/load with sample-rate validation;
- presets store parameters and the corpus/pack path, not the analysed audio;
- demo corpus generated at start-up so the instrument is immediately audible.

Not yet implemented: automatic corpus segmentation from long recordings, descriptor weighting presets, and multi-corpus layering.

## Metadata

| Field | Value |
|---|---|
| Company | ACNA Audio |
| Bundle ID | `audio.acna.lexicon` |
| Plug-in code | `AcLx` |
| Category | Fx |
| Formats | VST3 + Standalone |
| User data | `Documents\ACNA Audio\LEXICON` |
