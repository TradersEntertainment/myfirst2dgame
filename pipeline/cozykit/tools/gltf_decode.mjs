// cozykit ingest helper (copied from pipeline/_explore/tripo_eval/unpack_meshopt.mjs): decode a GLB that uses
// EXT_meshopt_compression + KHR_mesh_quantization into a plain GLB that Blender's bundled glTF importer can read.
//
// The npm packages live in a scratch folder (default /tmp/sunturn-tripo-tools, override with
// SUNTURN_TRIPO_TOOLS). ESM resolves bare imports relative to the script file, so this script
// loads the packages by absolute path through createRequire and can stay in the repository.
//
//   node unpack_meshopt.mjs <in.glb> <out.glb> [<in2.glb> <out2.glb> ...]
//
// Prints one JSON line per file: extensions before/after, primitives, triangles, vertices,
// attribute names, accessor component types before decoding, texture list.
import { createRequire } from 'node:module';
import { pathToFileURL } from 'node:url';
import path from 'node:path';

const tools = process.env.SUNTURN_TRIPO_TOOLS || '/tmp/sunturn-tripo-tools';
const req = createRequire(path.join(tools, 'package.json'));
const load = async (name) => import(pathToFileURL(req.resolve(name)).href);
const { NodeIO } = await load('@gltf-transform/core');
const { ALL_EXTENSIONS, EXTMeshoptCompression, KHRMeshQuantization } = await load('@gltf-transform/extensions');
const { dequantize } = await load('@gltf-transform/functions');
const { MeshoptDecoder, MeshoptEncoder } = await load('meshoptimizer');

await MeshoptDecoder.ready; await MeshoptEncoder.ready;
const io = new NodeIO().registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({ 'meshopt.decoder': MeshoptDecoder, 'meshopt.encoder': MeshoptEncoder });

const args = process.argv.slice(2);
if (args.length < 2 || args.length % 2) { console.error('usage: node unpack_meshopt.mjs <in.glb> <out.glb> [...]'); process.exit(2); }
for (let i = 0; i < args.length; i += 2) {
  const [src, dst] = [args[i], args[i + 1]];
  const doc = await io.read(src);
  const root = doc.getRoot();
  const before = root.listExtensionsUsed().map(e => e.extensionName);
  const info = { src, dst, extensions_before: before, primitives: 0, triangles: 0, vertices: 0, attributes: {}, textures: [] };
  for (const mesh of root.listMeshes()) for (const prim of mesh.listPrimitives()) {
    info.primitives += 1;
    const idx = prim.getIndices();
    const pos = prim.getAttribute('POSITION');
    info.vertices += pos.getCount();
    info.triangles += (idx ? idx.getCount() : pos.getCount()) / 3;
    for (const sem of prim.listSemantics()) {
      const a = prim.getAttribute(sem);
      info.attributes[sem] = `${a.getType()}/${a.getComponentType()}${a.getNormalized() ? '/norm' : ''}`;
    }
  }
  for (const t of root.listTextures()) {
    const s = t.getSize();
    info.textures.push({ name: t.getName(), mime: t.getMimeType(), w: s ? s[0] : null, h: s ? s[1] : null, bytes: t.getImage()?.byteLength });
  }
  await doc.transform(dequantize());
  for (const ext of root.listExtensionsUsed()) {
    if (ext.extensionName === EXTMeshoptCompression.EXTENSION_NAME || ext.extensionName === KHRMeshQuantization.EXTENSION_NAME) ext.dispose();
  }
  info.extensions_after = root.listExtensionsUsed().map(e => e.extensionName);
  await io.write(dst, doc);
  console.log(JSON.stringify(info));
}
