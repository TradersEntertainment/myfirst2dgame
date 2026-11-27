"""cozykit — Sunturn's production art toolkit (Blender bpy -> glTF -> Unreal).

Import with pipeline/ on sys.path. Importing the package does NOT import bpy: the contract
modules (vocab, glb, sidecar, validate, selftest, catalog, registry, paths) are plain Python
and run anywhere; the Blender modules (geo, foliage, materials, export, studio, build) import
bpy when they are imported themselves.

Module map (docs/COZYKIT.md has the full guide):
  vocab      the contract tables (slots, categories, budgets, layers, sway, sockets, limits)
  paths      repository / output / cache locations
  paint      numpy painter: strokes, jitter, gradients, dirt, surfaces, leaf atlas, atlas builder,
             deterministic encoders and the content-hash texture cache (/tmp)
  geo        bpy geometry: bevelled wonky solids, lathe / tube with UVs, booleans, half disc,
             UV projection into atlas regions, merge-into-one-mesh by slot
  foliage    card foliage: lobe + field normal blend, camera-facing winding, crossed tufts
  materials  the slot vocabulary as plain Principled BSDF materials (what Cycles renders = .glb)
  export     one object -> .glb (+ normaliser) -> sidecar
  glb        stdlib GLB reader / writer
  sidecar    analysis, sidecar document, catalogue entry
  validate   contract validator (CLI) ; selftest: the mutation self-test
  studio     neutral three-point preview rig + contact sheets
  registry   @asset registration for generators in pipeline/assets/<set>/*.py
  build      build CLI (incremental, any output root)
  catalog    assets.json fragment / merge CLI
"""
KIT_VERSION = '1.0'
