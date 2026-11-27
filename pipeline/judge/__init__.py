"""judge - the shared judge kit: one sheet format, one strip engine, one blind-viewer protocol, and the
discipline plug-ins that measure what agents cannot watch or hear (QUALITY_BAR §0 point 2).

Run from pipeline/:  /opt/sunturn/venv/bin/python -m judge <tool> ...   (see docs/quality/JUDGE_KIT.md)

Modules
  color       OKLab / OKLCh, CIEDE2000, WCAG contrast, Machado 2009 colour-vision simulation
  thresholds  pass marks from thresholds.json (each cites its QUALITY_BAR id; [P] = provisional)
  sheet       the one report format: <name>_report.jpg + <name>_report.json
  frames      loading frames: image sequence, video (ffmpeg), core frame dump
  strip       the one strip engine (contact sheet, onion skin, silhouettes, spacing chart, timing bar)
  blind       the blind-viewer protocol (neutral folder, fixed questions, banned words, scorer)
  frame       art WP1 frame report                            (A-1..A-4)
  fx          flicker, six-pixel sheet, pop, flash meters     (FX-1, FX-2, FX-8)
  motion      meters on core motion dumps                     (M-1..M-5)
  audio       loudness, repeat detector, phrase verifier, A/B page (S-1..S-4, S-9)
  ux          text height, contrast, colour vision, binding lint (U-3..U-5)
  text        lines, syllables, voice seconds, lint, loc parity (N-3, N-8)
  stubs       later plug-ins, specified but not built
Everything is plain numpy / scipy / pillow / soundfile; no network.
"""
__all__ = ["color", "thresholds", "sheet", "frames", "strip", "blind", "frame", "fx", "motion", "audio", "ux", "text"]
