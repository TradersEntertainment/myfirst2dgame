"""Shared colours for the cmn set. PROVISIONAL: the cmn assets here are storybook-style pipeline
proofs (opaque, foliage, emissive + light socket); the art direction moved to a naturalistic,
cinematic look on 2026-11-27 and they are not production content.

cmn assets travel through every chapter's colour script, so they are tinted neutrals: warm
woods, terracotta, cream, iron, brass, with no chapter accent baked in. Swatches are
(base, alt) hex pairs; index them by name with SW_INDEX.
"""
SWATCHES = [
    ('iron', '#3a3438', '#2a2428'),
    ('terracotta', '#c26a40', '#a8562f'),
    ('soil', '#5a4030', '#4a3426'),
    ('lamp_glass', '#ffd58a', '#ffc46a'),
    ('clay_light', '#d89a5a', '#c4864a'),
    ('leaf', '#4f7a34', '#3d6a2c'),
    ('red', '#d0473a', '#b83a30'),
    ('marigold', '#efb83a', '#e8a030'),
    ('teal', '#3f8088', '#357078'),
    ('wood_dark', '#6a4630', '#5a3a26'),
    ('wood_light', '#a8865e', '#94744e'),
    ('stone', '#c9b296', '#b49c80'),
    ('ginger', '#e08a3a', '#c87028'),
    ('brass', '#c9a04a', '#e0bc64'),
    ('cream', '#efe2c4', '#e0d0b0'),
    ('ink', '#3a2c34', '#2e2228'),
]
SW = {name: i for i, (name, _, _) in enumerate(SWATCHES)}
CELLS = [(b, a) for (_, b, a) in SWATCHES]


def swatches(at, rect=(0.5, 0.0, 1.0, 0.5), seed=9):
    """Add the standard 4x4 swatch block to an atlas; use at.cell('sw', SW['iron'])."""
    at.add_swatches('sw', rect, CELLS, grid=4, seed=seed)
    return at
