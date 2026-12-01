// Decode a Tripo Studio GLB (gltfpack: EXT_meshopt_compression + KHR_mesh_quantization)
// into a plain float GLB that Blender's glTF importer reads.
//
//   node decode_glb.mjs <in.glb> <out.glb>
//
// The textures (Color JPEG, ORM JPEG, NormalGL PNG) are copied through byte for byte.
// The output must be another file than the input (exit code 2 otherwise): the input is
// usually the only copy of a paid download.
// Dependencies are NOT installed here: they are taken from the tool folder that an
// earlier round set up (override with the environment variable TRIPO_TOOLS_DIR).
import fs from 'node:fs';
import { createRequire } from 'node:module';
import path from 'node:path';
import process from 'node:process';

const [inPath, outPath] = process.argv.slice(2);
if (!inPath || !outPath) {
  console.error('usage: node decode_glb.mjs <in.glb> <out.glb>');
  process.exit(2);
}

// True when both paths name one file: the same path (Windows does not tell upper from lower
// case), or, when the output exists already, the same file under another name (a link, a
// short name, a mapped drive).
function sameFile(a, b) {
  const ra = path.resolve(a);
  const rb = path.resolve(b);
  if (ra === rb || (process.platform === 'win32' && ra.toLowerCase() === rb.toLowerCase())) {
    return true;
  }
  try {
    const sa = fs.statSync(ra, { bigint: true });
    const sb = fs.statSync(rb, { bigint: true });
    return sa.ino !== 0n && sa.ino === sb.ino && sa.dev === sb.dev;
  } catch {
    return false; // the output is not there yet (a missing input is reported by the reader below)
  }
}
if (sameFile(inPath, outPath)) {
  console.error(
    `decode_glb: the output is the input file (${path.resolve(inPath)}); nothing written, give another output path`
  );
  process.exit(2);
}

const toolsDir = process.env.TRIPO_TOOLS_DIR || 'C:/Sunturn/.render-scratch/tripo-tools';
const require = createRequire(path.join(toolsDir, 'package.json'));
const { NodeIO } = require('@gltf-transform/core');
const { ALL_EXTENSIONS } = require('@gltf-transform/extensions');
const { dequantize } = require('@gltf-transform/functions');
const { MeshoptDecoder } = require('meshoptimizer');

await MeshoptDecoder.ready;
const io = new NodeIO()
  .registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({ 'meshopt.decoder': MeshoptDecoder });

const doc = await io.read(inPath);
const root = doc.getRoot();
const before = root.listExtensionsUsed().map((e) => e.extensionName);

for (const ext of root.listExtensionsUsed()) {
  if (ext.extensionName === 'EXT_meshopt_compression') ext.dispose();
}
await doc.transform(dequantize());

let tris = 0;
let verts = 0;
for (const mesh of root.listMeshes()) {
  for (const prim of mesh.listPrimitives()) {
    const pos = prim.getAttribute('POSITION');
    const idx = prim.getIndices();
    verts += pos ? pos.getCount() : 0;
    tris += idx ? idx.getCount() / 3 : pos ? pos.getCount() / 3 : 0;
  }
}
const textures = root.listTextures().map((t) => {
  const size = t.getSize();
  return {
    name: t.getName(),
    mime: t.getMimeType(),
    bytes: t.getImage() ? t.getImage().byteLength : 0,
    size: size ? `${size[0]}x${size[1]}` : null,
  };
});

await io.write(outPath, doc);
console.log(
  JSON.stringify(
    {
      in: inPath,
      out: outPath,
      extensions_before: before,
      extensions_after: root.listExtensionsUsed().map((e) => e.extensionName),
      meshes: root.listMeshes().length,
      materials: root.listMaterials().length,
      vertices: verts,
      triangles: tris,
      textures,
    },
    null,
    2
  )
);
