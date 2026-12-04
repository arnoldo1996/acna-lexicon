# ACNA LEXICON — design provenance

LEXICON is an independent implementation of corpus-based concatenative
synthesis. It does not contain, link or adapt source code from Samplebrain.

## Sources used

- D. Schwarz, G. Beller, B. Verbrugghe, S. Britton, “Real-Time Corpus-Based
  Concatenative Synthesis with CataRT”, ICMC 2006.
- D. Schwarz, “Concatenative Sound Synthesis: An Overview”, Journal of New
  Music Research, 2006.
- S. B. Davis, P. Mermelstein, “Comparison of Parametric Representations for
  Monosyllabic Word Recognition”, IEEE ASSP, 1980.
- L. Rabiner, R. Schafer, *Theory and Applications of Digital Speech
  Processing*, 2010.

## Prior art acknowledged

Samplebrain by Then Try This (GPL-2.0-or-later) is acknowledged as prior art
for the general idea of matching target blocks to a corpus of analysed blocks.
Only the concept is referenced. No Samplebrain code, UI assets, screenshots,
demo sessions, samples or naming are used.

## Implementation

- block segmentation and overlap: original code;
- MFCC filterbank and DCT: original implementation from the standard mel/MFCC
  description;
- spectral centroid, flatness, rolloff, RMS and zero-crossing descriptors:
  original code;
- nearest-neighbour search, novelty selection and block playback: original code;
- UI, theme and brand assets: ACNA Audio Brand System V1.
