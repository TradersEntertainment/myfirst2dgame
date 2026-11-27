"""Later plug-ins: specified here, not built (judge-kit brief: "build it only as far as wave 1 needs").
Each is built by the package named, inside pipeline/judge/, on the same Sheet / Clip / blind protocol.

    python -m judge stubs      lists them
"""

STUBS = {
    "camera": {
        "package": "camera-cinematics P3 dp-judge-kit (GAP_PLAN: Q05 follow-camera-v2 / Q04 image-stack users)",
        "bar": "C-1..C-4, C-7",
        "spec": "Frame-position plot: from a core replay log (camera and Lale per step) plot her screen x/y over "
                "time against the 22-26 % walking line and the 33-45 % trailing-edge band, lead/follow ease times, "
                "settle and drift after a stop (<= 1 px/s), look-ahead metres at run speed, occlusion % of Lale and "
                "karaltilar by foreground masks. Exposure over time: mean frame L per frame of an engine capture with "
                "the AD-47 rise ceiling (+0.15 L/s, +0.08 L in one frame) drawn on it (judge.frames.from_video + "
                "frame L). Temporal ghosts: per-pixel difference against a motion-compensated previous frame "
                "(optical flow from scipy) after cuts and fast pans; a ghost is a residual edge that follows the "
                "old position. Strip: judge.strip on captures.",
    },
    "identity": {
        "package": "identity-presentation ID-1 identity-instruments",
        "bar": "I-3, I-4, I-7, I-10",
        "spec": "Size ladder: one image at 16/24/32/64/184x69/320/1080 px on light and dark grounds (wordmark, icon, "
                "key image), each with the frame plug-in's five-value thumbnail and contrast; brand wall: every "
                "finished asset on one sheet at equal height; store mock: the capsule and screenshots placed in "
                "a neutral, unbranded storefront grid at real pixel sizes (never a copy of any real store's layout); "
                "micro-trailer: the first six seconds as a strip with and without sound markers. Blind protocol "
                "discipline 'identity' (what game, for whom, what do you do, what is the name).",
    },
    "beats": {
        "package": "narrative-localisation N-07 nar-beatstrips (with design-ux DX1 beat_strip.py)",
        "bar": "N-1, N-2, G-4, G-7",
        "spec": "Beat strip renderer: from a beat list JSON (scene, mode, minutes, intensity, shiver marks, story "
                "costs) draw the game as one horizontal timeline coloured by mode with an intensity curve and "
                "ACTION §7 violations (iron within 3 minutes of a shiver); and per shiver a 6-12 panel strip of "
                "greybox frames with one caption line each, labelled 'kroki / test', for blind readers (blind "
                "discipline 'story': who ended it, what did it cost).",
    },
    "lineup": {
        "package": "characters-creatures P5 judge-tools",
        "bar": "CH-1, CH-3, CH-5",
        "spec": "Character lineup: black silhouettes of the cast side by side at game size (194 px) and at 05:17 "
                "value and noon flat light, from renders or from the strip engine's dump silhouettes; confusion "
                "matrix: blind viewers name each silhouette from the cast list, the scorer fills the matrix "
                "(>= 90 % on the diagonal); wax meter: skin patch chroma/lightness gradient and specular share "
                "on the candle portrait; karalti value check (>= 0.04 L under its background, never pure black) "
                "via the frame plug-in's regions.",
    },
    "overdraw": {
        "package": "vfx FX1 remainder (overdraw_map.py), with Q02 flame-book",
        "bar": "FX-8",
        "spec": "Projected translucent layers per pixel from the core's particle and card list in a FrameView dump; "
                "heat map and the count of pixels above 4 / 8 layers.",
    },
    "audio-extra": {
        "package": "audio P3 remainder (voice_detect.py, tone_probe.py), Q10 audio-direction-and-theme",
        "bar": "S-1, S-7",
        "spec": "Formant/vibrato tracks for hidden vocals and walla intelligibility; an open audio-text embedding "
                "probe (children's cartoon vs field recording vs horror) as a flag, never a verdict; per-bus "
                "loudness when stems are captured.",
    },
}


def main(argv=None):
    for k, v in STUBS.items():
        print("%-12s %-10s %s" % (k, v["bar"], v["package"]))
        print("             " + v["spec"][:300] + ("..." if len(v["spec"]) > 300 else ""))
    return 0
