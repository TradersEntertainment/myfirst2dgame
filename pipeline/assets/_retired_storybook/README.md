Storybook look retired 2026-11-27 by the owner; kept as reference code for code-built architecture and foliage.

The build tool ignores this folder (set folders starting with `_` are skipped). These generators
use the cozykit API of 2026-11-27 (`@asset`, `k.atlas`, `k.material`, `geo`, `foliage`) under the
`storybook` profile. To try one, copy it (and `../cmn/_cmn.py` for the cmn ones) into a scratch set
folder and build with `--out /tmp/...`.

Measured by the cozykit lead on 2026-11-27: each built into /tmp in a fresh scene, exported and
validated (storybook profile, all OK). Previews of these were NOT rendered or reviewed in their
final form; treat the look as unreviewed.

| Asset | File | Triangles | Slots | .glb | Textures |
|---|---|---|---|---|---|
| cmn_bench_a | bench.py | 848 | opaque | 72 KB | 512 JPEG |
| cmn_bush_a | bushes.py | 725 | opaque, foliage | 103 KB | 256 JPEG + 512 PNG |
| cmn_bush_b | bushes.py | 914 | opaque, foliage | 103 KB | 256 JPEG + 512 PNG |
| cmn_cat_sleeping_a | cat.py | 680 | opaque | 66 KB | 512 JPEG |
| cmn_stone_wall_a | walls.py | 2,732 | opaque, foliage | 171 KB | 512 JPEG + 256 PNG |
| cmn_stone_wall_b | walls.py | 1,818 | opaque, foliage | 138 KB | 512 JPEG + 256 PNG |
| kap_cottage_a | cottage.py | 3,940 | opaque, emit_window, foliage | 333 KB | 1024 JPEG + 256 PNG |
| kap_tree_hero_a | trees.py | 3,832 | opaque, foliage | 310 KB | 512 JPEG + 512 PNG |
| kap_tree_small_a | trees.py | 2,138 | opaque, foliage | 163 KB | 256 JPEG + 512 PNG |

The cottage answers the B prototype's 637 KB problem: the vine became its own asset
(`kap_vine_a`, still built as a proof), bevels went to one segment (10.2k -> 3.9k triangles), and the
atlas stayed 1024 JPEG q84 for wall texel density; 333 KB with no size_reason needed.
