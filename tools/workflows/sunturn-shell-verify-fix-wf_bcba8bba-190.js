export const meta = {
  name: 'sunturn-shell-verify-fix',
  description: 'Step 1: mock-compile and adversarially review the never-compiled Unreal shell and editor setup script, fix confirmed findings, run an independent release gate, then write and walk through the Turkish setup guide',
  phases: [
    { title: 'Verify', detail: 'stub-header mock compile, three adversarial review lenses, toolchain research', model: 'opus' },
    { title: 'Fix', detail: 'editor Python setup fixes, then C++ shell fixes', model: 'opus' },
    { title: 'Gate', detail: 'independent re-verification; one more fix round only if blockers remain', model: 'opus' },
    { title: 'Guide', detail: 'Turkish setup guide for the owner and a beginner walkthrough review', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const OPUS = 'opus'
// The commit that predates all work of this workflow. The main session commits work-in-progress
// snapshots while agents run, so "git diff HEAD" is NOT a stable way to see what changed.
const BASE = '7a670ed'

// ------------------------------------------------------------------ shared preamble
const PREAMBLE = `
You are a senior Unreal Engine 5 engineer on SUNTURN (Gündöndü), a cozy 2.5D side-scrolling adventure shipping as a
UE5 C++ project. Repository root: ${REPO}.

CRITICAL CONTEXT. Unreal Engine cannot be installed or run on this machine (cloud Linux, no GPU). The project owner
- a beginner, Turkish-speaking, on Windows 11 with Visual Studio 2022 - will install Unreal Engine 5.8.x (the current
release; its build farm reportedly compiles with Visual Studio 2022 17.14 and the 14.44 MSVC toolchain) from the
Epic Games Launcher and compile and run the project on their own PC. Nothing written for Unreal can be compiled or
executed here, so every mistake costs a slow human round-trip. Precision and conservatism beat cleverness. If you
are not sure an engine API exists with that exact name and signature, do not rely on it: find a verified
alternative or a fallback.

WHERE THE PROJECT STANDS. In an earlier session (cut short when the owner's usage quota ran out) two engineers wrote
the UE5 project scaffold with a ~5,300-line shell "probe" (Sunturn/Source/Sunturn/Shell/, Sunturn/Config/,
Sunturn/Sunturn.uproject) and the editor-time Python setup package (Sunturn/Content/Python/, tests in
pipeline/tests/). Only their authors reviewed them; the planned mock compile, adversarial reviews and fix pass never
ran. Nothing has ever been compiled against a real engine. This workflow is that missing verification. The authors'
reports are in docs/handoff/reports/ (shell__shell_cpp-probe.md, shell__shell_python-setup.md,
shell__facts_ue-api.md, shell__assets_calibration.md): read the ones relevant to your task.

RULES.
- FIRST read docs/TECH_SPEC.md in full (binding; section 3 coordinates, 7 lighting, 8 camera, 9 shell and 11 working
  agreements matter most here).
- Engine API reference: docs/UE_API_FACTS.md (long; read the sections your task names) and its machine-readable twin
  docs/ue_api_facts.json (370 KB: do NOT read it end to end; query it with jq or python). Labels VERIFIED / KNOWN /
  UNSURE are explained in its section 0.
- When you doubt an engine API, check Epic's Python API reference with curl (static HTML, documents UE 5.8,
  reflected names only): https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>
  Fetch each page once and cache it under /tmp. Epic's C++ API pages sit behind a JavaScript challenge and the engine
  source is private: do not spend time on them.
- Write only inside the paths your task names. Never run state-changing git commands (git status / diff / log are
  fine). Scratch files go under /tmp/sunturn-<task>/, never into the repo.
- The director (the main session) commits and pushes work-in-progress snapshots of the whole tree every so often
  while you work, so HEAD moves under you. That is expected. "git status" and "git diff HEAD" therefore show only
  what changed since the last snapshot. To see everything that changed since this verification began, compare with
  the baseline commit ${BASE}: "git diff ${BASE} --stat", "git diff ${BASE} -- <path>", "git diff ${BASE} --name-status"
  (ignore tools/workflows/, which only holds the director's scripts).
- The machine has 4 CPU cores shared with other agents: keep builds to -j2 and leave no processes running.
- Environment (checked today): /opt/sunturn/venv/bin/python (Python 3.13 with bpy, numpy, pillow, fonttools,
  jsonschema; no pytest), python3, g++ 13.3, clang++ 18.1 with libc++, jq, node 22, curl.
- Sunturn/Source/Sunturn/Core/ is the portable std-only game core: unfinished, owned by another team. Do not edit it.
- Report honestly: say exactly what you ran and what you could not verify. A confident wrong claim about Unreal is
  the most expensive thing you can produce.
`

// ------------------------------------------------------------------ schemas
const FINDING_ITEM = {
  type: 'object',
  properties: {
    file: { type: 'string' },
    line: { type: 'number' },
    severity: { type: 'string', description: 'blocker (will not compile / link / boot) | major (wrong picture or behaviour) | minor' },
    title: { type: 'string' },
    detail: { type: 'string', description: 'What is wrong, the evidence (quote the line, the compiler message or the source you checked) and why you are confident. For grouped issues list every affected line here.' },
    fix: { type: 'string', description: 'Concrete suggested change' },
    confidence: { type: 'string', description: 'high | medium | low' },
    owner: { type: 'string', description: 'cpp | python | both | core | docs' },
  },
  required: ['file', 'severity', 'title', 'detail', 'fix', 'confidence', 'owner'],
}
const FINDINGS_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    findings: { type: 'array', items: FINDING_ITEM },
    table: { type: 'string', description: 'Optional PASS/FAIL table or other raw evidence' },
  },
  required: ['summary', 'findings'],
}
const GATE_SCHEMA = {
  type: 'object',
  properties: {
    verdict: { type: 'string', description: 'ship | fix-needed' },
    summary: { type: 'string' },
    findings: { type: 'array', items: FINDING_ITEM },
  },
  required: ['verdict', 'summary', 'findings'],
}

// ------------------------------------------------------------------ Verify: mock compile
const STUBS_PROMPT = PREAMBLE + `
## Your task: the MOCK COMPILE harness, kept in the repository for all future shell work

We cannot compile against Unreal. The next best thing is a set of stub headers that declare exactly the engine API
recorded in docs/ue_api_facts.json (and nothing else), plus a script that syntax-checks every shell .cpp against
them. If the shell uses a symbol that is not in the verified facts, uses one with a wrong signature, or forgets an
include, the mock compile must fail. That is the point: the harness is a strict gate, not a rubber stamp.
(The shell's author built a similar private harness in a scratch directory that no longer exists and reports that the
shell passed it. Yours is independent, and it stays in the repo.)

Read: docs/UE_API_FACTS.md sections 0-5 and 7-9 fully (skim 6 and the section 10 tables; query the JSON instead),
then every file under Sunturn/Source/ except Core/, Sunturn/Config/ and Sunturn/Sunturn.uproject.

### Deliver
Write only inside ${REPO}/native/ue_stubs/, ${REPO}/native/mock_compile.sh, /tmp/sunturn-stubs/ and - additions or
corrections backed by evidence only - the two facts files.

1. native/ue_stubs/gen_stubs.py: generates the stub include tree from docs/ue_api_facts.json into
   native/ue_stubs/include/ at the SAME include paths Unreal uses (CoreMinimal.h, Components/StaticMeshComponent.h,
   GameFramework/HUD.h, Engine/Canvas.h, Dom/JsonObject.h, ...). Support code that cannot be derived from the JSON
   (TArray / TMap / TSet / TObjectPtr / TWeakObjectPtr / TSharedPtr templates, FString with operator* and Printf,
   TEXT, UE_LOG and the log-category macros, UCLASS / UPROPERTY / UFUNCTION / GENERATED_BODY as empty macros, Cast,
   NewObject, CreateDefaultSubobject, LoadObject, core math types, FKey / EKeys, module macros) lives in
   native/ue_stubs/handwritten/ and is kept MINIMAL and strict: declare only what the facts file lists as VERIFIED
   or KNOWN. Mirror the semantics that catch real bugs:
   - FVector / FRotator / FQuat / FTransform components are double, FLinearColor is float, FVector2D and FVector2f
     are distinct types;
   - explicit constructors where Unreal has them; const-correctness; TObjectPtr<T> to raw T* conversions as in
     Unreal; UObject pointers are not implicitly convertible between unrelated classes;
   - headers do NOT transitively include each other more than Unreal's really do (a .cpp that forgets
     Components/PointLightComponent.h must fail). Where you are unsure whether a real engine header pulls in
     another, model the STRICTER case and say so in the README, so the shell ends up including what it uses;
   - members the facts mark as private or protected in C++ are not accessible.
   Each generated header starts with a comment naming the facts entries it came from. The generated include/ tree is
   build output: regenerate it from the script on every run and ignore it with a .gitignore placed INSIDE
   native/ue_stubs/.
2. Auto-generated empty X.generated.h for every shell header that includes one.
3. native/mock_compile.sh: regenerates the stubs, then checks every .cpp under Sunturn/Source/Sunturn/Shell/ with
   BOTH clang++ and g++ (-std=c++20 -fsyntax-only -fno-exceptions -fno-rtti; include paths: the stub tree and
   Sunturn/Source/Sunturn) in two text modes:
   - wide mode: TCHAR is a 16-bit character type and TEXT("x") a wide literal, so narrow/wide mix-ups fail;
   - format mode: TCHAR is char and the UE_LOG / FString::Printf stubs carry a printf format attribute, so "%s" with
     an FString object, "%d" with an int64 / size_t / double and missing arguments fail (Unreal validates format
     strings at compile time).
   Warning policy = errors, mirroring what MSVC + UnrealBuildTool reject or what we refuse to ship unverified:
   shadowing of locals, parameters and members including inherited ones (MSVC C4456-C4459 are errors in Unreal;
   g++ -Wshadow is the closest match), -Wundef, format mismatches, missing return, unused local variables, use of
   uninitialised variables, and implicit narrowing double->float / 64->32 bit / sign changes (Unreal 5 math is
   double; our policy is an explicit cast at every narrowing site).
   The script prints a per-file PASS/FAIL table per compiler and mode, exits non-zero on any failure, accepts an
   optional list of files, and finishes in well under two minutes with -j2.
   It also runs native/ue_stubs/uht_lint.py, a small UHT/UBT-ish lint: X.generated.h is the last include of its
   header; every UCLASS/USTRUCT has GENERATED_BODY; class-name prefixes match the base (A actors, U objects,
   F structs, E enums); UPROPERTY only on types UHT supports and never on std types; every UObject-pointer member is
   a UPROPERTY (GC safety); no brace-initialised arrays or other constructs UHT chokes on inside UCLASS bodies;
   types used in UFUNCTION/UPROPERTY declarations are forward-declared or included; each shell header is
   self-contained (compiles when included first); own header first in every .cpp; no monolithic Engine.h /
   EngineMinimal.h; the .uproject is valid JSON with the module listed; the Build.cs dependency modules cover the
   module of every engine header the shell includes (map include -> module from the facts JSON); the three ini files
   parse and every key is in the facts ini table (list the ones that are not); every file under Shell/ is pure ASCII.
   And a name-collision check: for every engine class our classes derive from (AActor, AGameModeBase,
   APlayerController, AHUD, UObject, ...) download its Python reference page plus the pages of its bases, extract the
   reflected property and method names, convert them to the C++ spelling, and flag any of OUR member variables, and
   any local or parameter inside that class's methods, whose name equals an inherited engine member (MSVC C4458
   "declaration hides class member" is an error in Unreal, and the stubs only know the members listed in the facts).
   Cache the pages under /tmp/sunturn-stubs/pages/ and keep the extracted name lists in
   native/ue_stubs/inherited_names.json so the check runs offline afterwards.
4. Run it. For every failure decide honestly: is the SHELL wrong (then report it; do NOT edit shell code, a
   colleague fixes it in the next phase), or are the stubs / facts incomplete? If the facts are incomplete, verify
   the missing API against Epic's Python reference with curl before adding it to BOTH facts files with the right
   label and regenerating; never add something to the stubs just to make the compile pass. An API you cannot verify
   stays out of the stubs and becomes a finding against the shell. When you edit docs/ue_api_facts.json, write it
   atomically (temp file, validate, rename), preserve its formatting, and afterwards run
   /opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py (it cross-checks the Python package against the
   same file and must stay green; other agents are reading the facts files while you work).
5. Prove the harness bites: a mutation self-test kept as native/ue_stubs/selftest.sh and run by
   "native/mock_compile.sh --selftest". On temporary copies of shell files under /tmp inject at least eight different
   deliberate errors - a member that is not in the facts, a wrong argument count, a missing include, a local that
   shadows an inherited engine member, an FString passed to %s without the star, an implicit double->float
   narrowing, a narrow string literal where TCHAR is expected, a UObject pointer member without UPROPERTY - and
   show that each one is caught.
6. native/ue_stubs/README.md: what this is, what it can and cannot catch (be blunt), how to run it, how to add a
   newly verified API.

### Final answer (structured output)
summary: what you built, the final PASS/FAIL picture, the self-test result, the facts you added with their evidence.
findings: every place where the SHELL (or the project / config files) is wrong or relies on unverified API: file,
line, severity, title, detail (the exact compiler message or lint line), fix, confidence, owner "cpp". Group
repetitive issues: ONE finding per file and error class, listing every affected line in the detail. Do not report
stub limitations as shell findings.
table: the per-file PASS/FAIL table as text.
`

// ------------------------------------------------------------------ Verify: adversarial lenses
const REVIEW_COMMON = PREAMBLE + `
You are an ADVERSARIAL REVIEWER. Assume the code is wrong until you have convinced yourself otherwise. Do not edit
any repository file. Do not report style nits. Report only things that will actually break the build, break at
runtime or visibly misbehave on the owner's machine, each with evidence (quote the line; for engine facts cite the
facts entry or the Python reference page you checked). Prefer fewer, well-proven findings over many guesses, merge
duplicates into one finding per root cause, and mark your confidence honestly: "high" = you verified it against a
source or it follows from the language rules; "medium" = strong engine knowledge but unverifiable here; "low" = a
suspicion worth a comment or a fallback.
A colleague is building a stub-header mock-compile harness in native/ue_stubs/ at this very moment: ignore that
directory, do not wait for it and do not run it.
For each finding give: file, line, severity ("blocker" = will not compile / link / boot; "major" = wrong picture or
wrong behaviour; "minor" = worth fixing while we are here), title, detail, fix (a concrete change, with the exact
replacement code or API where you can), confidence, and owner: "cpp" (shell C++, Build.cs / Target.cs, ini,
uproject, probe.json), "python" (Content/Python, pipeline/tests, the fake unreal module), "both" (the contract
between them, e.g. gen_manifest.json), "core" (something in Source/Sunturn/Core that would break the Unreal build:
record only, another team fixes it) or "docs".
In the summary also list the things you checked and found CORRECT that a later reader might doubt: it stops the
fixer from "fixing" them.
`

const LENSES = [
  {
    key: 'compile',
    prompt: REVIEW_COMMON + `
## Your lens: WILL IT COMPILE AND LINK in real Unreal 5.8 (and ideally 5.5-5.7) with MSVC 14.4x (Visual Studio 2022), UnrealHeaderTool and UnrealBuildTool?
Read: docs/UE_API_FACTS.md sections 0-5 and 7-9 fully and the section 10 tables for the classes the shell uses;
EVERY file under Sunturn/Source/Sunturn/Shell/ (31 files), Sunturn/Source/*.Target.cs,
Sunturn/Source/Sunturn/Sunturn.Build.cs, Sunturn/Config/*.ini, Sunturn/Sunturn.uproject.
Walk every file as the Unreal Header Tool, then as UnrealBuildTool, then as the MSVC compiler, then as the linker:
- .uproject / Target.cs / Build.cs correctness; module name consistency; a dependency module for every include;
  what BuildSettingsVersion.Latest and EngineIncludeOrderVersion.Latest really switch on in 5.8 (C++ standard,
  warning levels that become errors, format-string validation, undefined-identifier and shadow warnings, unsafe
  type-cast warnings, deprecation handling) and whether each choice in Build.cs (NoPCHs, bUseUnity = false,
  CppStandard, PrivateIncludePaths.Add(ModuleDirectory)) is valid as written in 5.8.
- UHT rules: UCLASS / USTRUCT / GENERATED_BODY placement, X.generated.h last, supported UPROPERTY types, class
  prefixes, the module API macro, constructors, forward declarations of types used in UPROPERTY / UFUNCTION
  signatures, headers living directly in the module folder tree without Public/Private, include paths like
  "Shell/X.h" and how UHT / UBT resolve them.
- Includes: with NoPCHs and non-unity builds every .cpp must include what it uses. For each .cpp list every engine
  type, function and macro it uses and the header that provides it; report each missing include. This is the most
  likely class of first-build error: be exhaustive (a table per file is welcome in the "table" field).
- Signatures: every engine call against the facts files; const-correctness; FVector double vs float narrowing;
  FVector2D vs FVector2f; int32 vs size_t; TCHAR conversions (lifetime of UTF8_TO_TCHAR / TCHAR_TO_UTF8
  temporaries!); UE_LOG format / argument mismatches; shadowed variables (C4456-C4459 are hard errors), including
  locals or parameters that hide members inherited from AActor / APlayerController / AHUD / AGameModeBase / UObject
  (check our identifiers against the reflected member names on the Python reference pages of those classes); unused
  results of nodiscard functions; API deprecated or removed by 5.8; enumerator spelling (the Python reference
  upper-cases enumerators, so the C++ casing in the facts is from memory: treat each one the shell uses as suspect
  and say how sure you are); C++ access level of members the shell touches directly (several reflected UPROPERTYs
  are private or protected in C++ and need setters).
- Linker: every declared function defined; no duplicate definitions across .cpp files (check inline / static in
  headers); static members defined; the log category declared once and defined once; IMPLEMENT_PRIMARY_GAME_MODULE
  exactly once.
- Anything that differs between 5.5, 5.6, 5.7 and 5.8.
- The portable core shares the module. Sunturn/Source/Sunturn/Core/*.cpp (std-only C++, compiled here with g++ and
  clang at -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror in six configurations including libc++, all green
  today) will be compiled by MSVC under UnrealBuildTool's flags in the same module, and the probe build fails if
  any of those files fails. Do NOT review its logic. Do work out, concretely, how UBT compiles a std-only .cpp in
  this module (forced includes, /W4, which warnings are errors, exceptions and RTTI off and what that means for the
  MSVC standard library, /permissive-, /Zc flags) and scan the Core sources with grep for constructs that g++ and
  clang accept and MSVC rejects (GNU extensions and attributes, __builtin_*, constexpr calls to <cmath> functions,
  designated-initialiser or aggregate quirks, std includes that libstdc++ / libc++ provide transitively but MSVC's
  STL does not, M_PI, ssize_t, zero-length arrays, names that collide with macros UBT defines on the command
  line). Report concrete hits with owner "core", and say plainly how big you judge this risk to be and what the
  cheapest robust mitigation is.`,
  },
  {
    key: 'runtime',
    prompt: REVIEW_COMMON + `
## Your lens: WILL IT BOOT AND SHOW THE RIGHT PICTURE on the first Play-in-Editor in Unreal 5.8?
Read: docs/UE_API_FACTS.md sections 1, 2, 4, 5, 7-9 and the section 10 tables you need; EVERY file under
Sunturn/Source/Sunturn/Shell/, Sunturn/Config/*.ini, Sunturn/Content/Sunturn/Data/probe.json;
docs/handoff/reports/shell__assets_calibration.md and the picture previews/assets/cal/cal_scene_expected.jpg (look
at it: it is the reference the owner's screenshot will be compared with).
Simulate the engine frame by frame from pressing Play in the empty /Engine/Maps/Entry map:
- Who is spawned when (game mode, controller, HUD, default pawn, spectator, director)? Is anything used before it
  exists? What does the game mode's default pawn do: does an engine DefaultPawn appear, move with WASD or show its
  mesh? Is the view target set reliably and can anything steal it back (auto-managed camera target, possession)?
  Does ticking start, and in which order relative to the controller and the HUD? Are runtime-created components
  registered, attached and movable? Can anything be garbage-collected while in use? Any null dereference on a
  missing asset / font / file? What happens on Stop and on a second Play (stale state, console variables or
  scalability settings left changed in the editor)?
- Scene-space to Unreal conversion (TECH_SPEC section 3): verify the maths by hand with concrete vectors and a
  concrete non-trivial quaternion; verify the vertical-to-horizontal FOV conversion; verify that the camera really
  looks along -Y with +X to the right and +Z up; verify the yaw sign; verify that the placements in probe.json land
  where cal_scene_expected.jpg shows them.
- Lighting units and exposure (TECH_SPEC section 7): compute by hand the expected EV100 at noon, dusk and night with
  the settings used and the exposure clamp and bias; could the image be black, blown out or grey? Is the sky-light
  real-time capture set up so the sky changes when the sun moves? Are both directional lights flagged as atmosphere
  lights with the right indices, and what happens to the moon while the sun is up? Is volumetric fog actually
  enabled by the settings used? Depth of field: compute the blur circle in pixels at the foreground and far layers
  from the focal length implied by the FOV and the sensor width. Does anything in /Engine/Maps/Entry or the default
  post-process chain fight our settings?
- Input: will key polling work in PIE (focus, input mode, mouse capture) and in Standalone? Are "just pressed"
  semantics correct when frames are long? IMPORTANT: Unreal's BaseInput.ini ships DebugExecBindings that are active
  in every non-shipping build - to our knowledge F1 = "viewmode wireframe", F2 = "viewmode unlit", F3 = "viewmode
  lit", F4 = detail lighting, F5 = "viewmode shadercomplexity", F9 = "shot showui" (a screenshot, useful to us),
  F11 = fullscreen - and the editor adds its own PIE shortcuts (F8 eject, Shift+F1 mouse release, Esc stop, F10,
  F11). TECH_SPEC 9.3 gives the shell F1 (overlay), F2 (quality), F5 (reload), F9 (diagnostics). Work out what
  really happens when the owner presses each of those keys, and propose the most conservative fix that keeps the
  shell's keys (for example clearing the array in DefaultInput.ini under [/Script/Engine.PlayerInput] with
  "!DebugExecBindings=ClearArray" and re-adding only the F9 screenshot: check the exact section, key and syntax as
  far as you can and say what is unverifiable), plus the fallback sentence the owner's guide needs if that does not
  work ("press F3 to return to the lit view").
- HUD: virtual-canvas scaling and letterboxing maths at 1920x1080, 2560x1440, 1280x800, a narrow editor viewport
  (for example 1100x620) and a DPI-scaled PIE window; font loading from TTF and the engine-font fallback; UTF-8 text
  with Turkish characters end to end (file -> FString -> canvas); what the owner sees if the Slate font path draws
  nothing.
- Failure messaging: with no manifest, an empty manifest, a half-finished import, a manifest naming assets that were
  deleted. Are the on-screen messages (Turkish first, then English) accurate about what to do next?
- Diagnostics: does F9 write Saved/SunturnDiagnostics.txt reliably (directory creation, UTF-8, a Turkish user name
  in the path)? Would the report really let us diagnose a wrong picture from afar: what is missing from it?
- Performance foot-guns: per-frame allocations, MarkRenderStateDirty storms, recreating MIDs or components every
  frame, synchronous loads in Tick.`,
  },
  {
    key: 'setup',
    prompt: REVIEW_COMMON + `
## Your lens: WILL THE EDITOR PYTHON SETUP WORK on a real Windows Unreal Editor 5.8, first launch, Turkish locale?
Read: docs/UE_API_FACTS.md sections 0-2 and 6-9 and the editor-Python tables in section 10; every file under
Sunturn/Content/Python/; pipeline/tests/ (test_setup.py and the fake unreal module); docs/SETUP_SCRIPT.md; the
manifest reader on the C++ side (Sunturn/Source/Sunturn/Shell/SunturnAssetLibrary.h/.cpp and SunturnFiles.h/.cpp);
the .uproject plugin list; the repository .gitignore; and list what it will import (Sunturn/SourceAssets: 3
calibration .glb files and 239 audio files, 46 of them .ogg).
- Does init_unreal.py run at the right time, and can it ever break or hang editor startup? What happens while
  shaders compile, while the asset registry is still scanning, if the owner presses Play during the import, if the
  editor is closed mid-import, and on the second launch?
- Check every unreal.* name used against the facts files and Epic's Python reference (curl): class names, method
  names, editor property names, enum member names, argument order, keyword names, static vs instance. In UE 5.8
  several things the script touches are deprecated (AssetImportTask.result, combine_static_meshes,
  set_material_usage, ...): what does a deprecated property or function do when used from Python in 5.8 - warn,
  raise, or silently do nothing? The fake unreal module is only as good as its author: hunt for places where the
  fake is MORE PERMISSIVE than the real API (the tests would then prove nothing) and for behaviour the fake invents.
- Interchange glTF import in 5.8: is it really non-interactive with automated=True? asynchronous? where do the
  created assets land and how are they named for a file with one mesh, three materials and three textures? Will
  discovery find the static mesh and nothing else? What if Interchange creates sub-folders, names the mesh after the
  scene node, or leaves a scene / level / actor asset behind?
- Audio: 239 files in one go - time, memory, editor responsiveness; .ogg support in SoundFactory in 5.8; what the
  owner sees meanwhile; whether importing all audio is even necessary for the probe (which sound ids does the probe
  actually play?).
- Paths: backslashes, spaces, non-ASCII user names, long paths (MAX_PATH with /Game/Sunturn/Gen/Meshes/<id>/...),
  read-only files, the Saved directory not existing yet. The encoding of every open(). Locale: any float formatting
  or parsing that breaks with decimal commas; any use of the locale module.
- Idempotence and state-file corruption. Atomic manifest write on Windows (os.replace semantics, antivirus holding
  the file).
- Does the manifest written here match, field for field and type for type, what SunturnAssetLibrary.cpp reads?
  Trace one asset id (cal_board) from the .glb on disk to the UStaticMesh pointer in C++ and one audio id to the
  USoundBase pointer. Does the C++ side cope with the "note" key and with enhancement entries that are not built?
- Materials built with MaterialEditingLibrary: pin names, property enum names, the recompile and save sequence, what
  happens on the second run.
- Source-control hygiene: everything the script creates must be git-ignored (check .gitignore against the real
  output paths) and nothing it needs may be ignored.
Also run the Python tests yourself (/opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py) and report
the summary line.`,
  },
]

// ------------------------------------------------------------------ Verify: toolchain research (feeds the guide)
const RESEARCH_PROMPT = `
You are a meticulous technical researcher helping a Turkish-speaking beginner set up Unreal Engine 5 C++
development on Windows 11. Today is 27 November 2026. They already have Visual Studio 2022 installed (version and
workloads unknown) and do NOT have Unreal Engine or the Epic Games Launcher. They will build a small C++ project
(one runtime module named Sunturn, PythonScriptPlugin and EditorScriptingUtilities enabled, no binaries in the
repository, hosted in a private GitHub repository) with a launcher-installed engine. A colleague will turn your
notes into a step-by-step guide, so exact, current names of buttons, menu items, installer options and paths
matter more than prose.

Use web search and page fetches (Epic's documentation at dev.epicgames.com often needs a real browser: try the
fetch, then search-result snippets, the Epic forums, learn.microsoft.com and reputable recent tutorials). Prefer
primary sources (Epic release notes and docs, Microsoft docs). Do not write any file in the repository. Never put
the project's or the owner's name in a search query. For every fact give the source URL and mark it CONFIRMED
(seen in a primary source), REPORTED (secondhand: a forum quote or a tutorial) or FROM MEMORY.

Questions:
1. What is the newest Unreal Engine 5 release offered by the Epic Games Launcher today (we believe 5.8, with 5.8.x
   hotfixes)? Its release date and latest hotfix.
2. UE 5.8 official Windows development requirements: supported Visual Studio versions (minimum and recommended VS
   2022 version: we believe the build farm uses VS 2022 17.14 with the 14.44.35207 MSVC toolchain and Windows SDK
   10.0.22621; the status of Visual Studio 2026 and the reported "5.8.1 project fails to build with Visual Studio
   2026" problem), the MSVC toolset version(s) UnrealBuildTool accepts or prefers, the Windows SDK version, .NET
   requirements. What exactly must be ticked in the Visual Studio Installer: workloads ("Game development with
   C++", "Desktop development with C++", ".NET desktop development"?) and individual components (which MSVC v143
   build tools entry, which Windows 10/11 SDK, "Unreal Engine installer", "Unreal Engine Test Adapter", "IDE
   support for Unreal Engine", C++ profiling tools, AddressSanitizer ...), named as the installer names them today.
   How does a beginner see the installed VS version and update it (Visual Studio Installer -> Update; Help ->
   About)?
3. Installing the engine: Epic Games Launcher download page, account, Unreal Engine tab -> Library -> "+" ->
   version -> Install; the install options worth unticking to save disk (target platforms, editor symbols for
   debugging, starter content, templates) and what must stay; download size and installed size of 5.8 with those
   choices; the default install path (C:\\Program Files\\Epic Games\\UE_5.8).
4. Minimum and recommended hardware for the 5.8 editor with Lumen and virtual shadow maps (a GPU with DirectX 12 /
   Shader Model 6, VRAM, RAM, free disk), and what happens on weaker GPUs.
5. Opening a C++ project that ships without binaries using a launcher engine:
   (a) double-clicking the .uproject (when EngineAssociation is "5.8" versus blank) and the "missing modules ...
   would you like to rebuild them now?" dialog: what it builds and where its build log goes when it fails (for
   example Saved/Logs, or %LOCALAPPDATA%\\UnrealBuildTool\\Log.txt);
   (b) right-click -> "Generate Visual Studio project files" / "Switch Unreal Engine version..." on Windows 11 (the
   "Show more options" context menu), opening the .sln, the "Development Editor" + "Win64" configuration, Build,
   running with F5 / "Local Windows Debugger", and where errors appear (Error List versus Output);
   (c) the command line: "<engine>\\Engine\\Build\\BatchFiles\\Build.bat" SunturnEditor Win64 Development
   -Project="<full path>\\Sunturn.uproject" -WaitMutex : confirm the exact arguments for 5.8, the exit-code
   behaviour and where UnrealBuildTool writes its log, so that a small .bat helper can capture the whole build
   output into one text file the beginner can send back. Is there a reliable way for a batch file to find where
   the launcher installed the engine (registry key, or C:\\ProgramData\\Epic\\UnrealEngineLauncher\\LauncherInstalled.dat)?
   Also how to start the editor on the project from the command line
   ("<engine>\\Engine\\Binaries\\Win64\\UnrealEditor.exe" "<uproject>").
6. First-launch facts a beginner will worry about: shader compilation time, any "project file is out of date /
   convert" prompts, plugin prompts, where Window -> Output Log is and how to switch its input box to Python in
   5.8, how to start Play In Editor (toolbar button, Alt+P), why keys only work after clicking in the viewport, how
   to stop (Esc), where engine screenshots are saved (console command "shot", F9 -> Saved/Screenshots/WindowsEditor),
   how to take a Windows screenshot (Win+Shift+S).
7. Getting a private GitHub repository branch onto the PC and updating it later, for a beginner: GitHub Desktop
   (install, sign in, File -> Clone repository, choosing a branch, Fetch origin / Pull) versus Git for Windows (git
   clone -b <branch> ...; git pull). Path advice for Unreal projects: a short path, no non-ASCII characters, not
   inside OneDrive / Desktop / Documents - find evidence for each claim (long-path and Unicode-path build
   problems).
8. Any known 5.8 / 5.8.1 issues that would bite a brand-new C++ project (build errors with specific VS updates or
   toolsets, Windows SDK problems, Python plugin or Interchange glTF import regressions).

Final answer: structured notes under those eight headings, at most about 1,800 words, each fact tagged CONFIRMED /
REPORTED / FROM MEMORY with its URL, and a last section "Open questions" listing what you could not confirm.
`

// ------------------------------------------------------------------ Fix prompts
function fix_py_prompt(findings_json, round_note) {
  return PREAMBLE + `
## Your task: FIX what the verification found in the EDITOR SETUP PACKAGE, and keep its tests honest
${round_note}
Read: docs/UE_API_FACTS.md sections 0-2 and 6-9, and the editor-Python tables in section 10 as needed; every file
under Sunturn/Content/Python/ and pipeline/tests/; docs/SETUP_SCRIPT.md; the manifest reader on the C++ side
(Sunturn/Source/Sunturn/Shell/SunturnAssetLibrary.h/.cpp, SunturnFiles.h/.cpp), which is read-only for you.

Below are the findings addressed to you (owner "python" or "both") from the adversarial reviewers. They may overlap
and some may be wrong. For EACH finding: check it against the code and the facts (verify engine API against Epic's
Python reference with curl when in doubt), then either fix it properly or reject it with a one-line reason. Fix
root causes, not symptoms. Keep the code defensive, stdlib-only, Python 3.9-compatible in syntax, and commented
for a beginner.

Test discipline (this is what makes the tests worth anything): when a finding shows that the fake unreal module is
more permissive than the real API or invents behaviour, first tighten the FAKE (and add or adjust a test) so the
suite goes RED for the right reason, then fix the package until it is GREEN. Every fix gets a test that would have
caught it. Never loosen the fake to get green. The fake stays strict: an unknown attribute raises AttributeError and
every implemented name carries its "# facts:" comment; new engine names go into BOTH facts files first, with the
Python reference page you checked as evidence (edit the JSON atomically and preserve its formatting).

Director's decisions for this pass (binding):
- The owner installs UE 5.8.x. Where the 5.8 API differs from older engines, try the 5.8 way first and keep the
  older way as a guarded fallback.
- The first launch must be calm: no dialogs, no long editor freezes, a clear progress line in the Output Log every
  few seconds, and the final summary line unchanged ("Sunturn setup finished: N meshes, M sounds, K errors").
- The manifest format in docs/SETUP_SCRIPT.md is a contract with the C++ shell. Do not change it unless a finding
  proves it must change; if you do, document the exact new shape.
- TECH_SPEC is binding. If a finding argues that a TECH_SPEC choice itself is wrong, do not change the choice:
  implement the smallest safe mitigation if there is one and report the argument under SPEC QUESTIONS.
- Git hygiene: everything the script creates on the owner's machine must already be ignored by the repository
  .gitignore; if something is not, do not edit .gitignore yourself: list the exact lines to add in your answer.

You may write inside ${REPO}/Sunturn/Content/Python/, ${REPO}/pipeline/tests/, ${REPO}/docs/SETUP_SCRIPT.md, the
two facts files (additions or corrections with evidence) and /tmp/sunturn-fixpy/. Nothing else: no C++, nothing
under native/.

After fixing: run /opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py until it is green; byte-compile
every package file (python3 -m py_compile); re-read every file you touched once more as the Unreal Python
interpreter on Windows would run it.

FINDINGS (JSON):
${findings_json}

Final answer (plain text, with exactly these headings):
DISPOSITIONS - one line per finding id: fixed / rejected + why.
TESTS - the unittest summary line and the number of tests before / after.
MANIFEST CONTRACT - the exact JSON shape the package writes now, with one filled-in example for cal_board, one
audio id and the enhancements block.
CPP_FOLLOWUPS - a precise list of anything the C++ shell must change to match what you did (or "none").
GITIGNORE - lines to add (or "none").
SPEC QUESTIONS - or "none".
REMAINING RISKS - ranked, with the log line the owner would see for each.
`
}

function fix_cpp_prompt(findings_json, py_report, round_note) {
  return PREAMBLE + `
## Your task: FIX what the verification found in the C++ SHELL and the project files, then prove the tree is consistent
${round_note}
Read: docs/UE_API_FACTS.md sections 0-5 and 7-9 fully and the section 10 tables as needed; every file under
Sunturn/Source/Sunturn/Shell/, the .cs files, Sunturn/Config/, Sunturn/Sunturn.uproject,
Sunturn/Content/Sunturn/Data/probe.json; native/ue_stubs/README.md and native/mock_compile.sh (the mock-compile
harness a colleague has just built: run it first to see the starting state).

Below are (1) the findings addressed to you from the stub-header mock compile and three adversarial reviewers
(compile lens, runtime lens, editor-setup lens) and (2) the report of the colleague who has just finished fixing
the Python setup package: its MANIFEST CONTRACT section is now the truth the C++ reader must match, and its
CPP_FOLLOWUPS are work items for you. Findings may overlap and some may be wrong. For EACH finding: check it
against the code and the facts (verify engine API against Epic's Python reference with curl when in doubt), then
either fix it properly or reject it with a one-line reason. Fix root causes, not symptoms. Keep the code
conservative, plain and commented for a beginner (TECH_SPEC 9.1). When a fix needs engine API that is not in the
facts files, verify it and add it there first (both files, right label, evidence; edit the JSON atomically and
preserve its formatting), then regenerate the stubs - never the other way round. A fix that swaps one unverified
API for another is not a fix: prefer the option whose names are VERIFIED, and give every UNSURE dependency a
fallback path in code.

Director's decisions for this pass (binding):
D1. Engine: the owner installs UE 5.8.x with Visual Studio 2022. Set "EngineAssociation": "5.8" in
    Sunturn.uproject (a launcher-installed 5.8 then opens the project without a version prompt). Keep the code
    valid for 5.5-5.7 where that costs nothing, but 5.8 wins every conflict.
D2. The first build must not die on something avoidable: zero findings left in the mock compile (all compilers and
    modes), an explicit cast at every narrowing site, every .cpp including what it uses, no identifier that hides
    an inherited engine member.
D3. Keys: keep F1 (overlay), F2 (quality), F5 (reload), F9 (diagnostics) as TECH_SPEC 9.3 says, and stop the
    engine's debug key bindings from fighting them (see the runtime findings). Pressing F9 should leave the owner
    with BOTH Saved/SunturnDiagnostics.txt and a screenshot file if that can be done with VERIFIED or KNOWN means;
    the diagnostics report and the on-screen overlay must say where the files were written.
D4. Sunturn/Source/Sunturn/Core/ belongs to another team and is unfinished: do not edit it. Findings with owner
    "core" are only recorded: copy them, unedited in substance, into ${REPO}/native/INTEGRATION_NOTES.md as ONE new
    appended entry (that file is append-only; follow its entry format, owner tag SHELL-VERIFY) so the core team
    sees them.
D5. Failure messages on screen are Turkish first, then English, and tell the owner exactly what to do next.
D6. Do not grow the probe. No new features beyond what a finding needs.
D7. TECH_SPEC is binding. If a finding argues that a TECH_SPEC choice itself is wrong (for example NoPCHs /
    non-unity, the single module, the Entry map), do not change the choice: implement the smallest safe mitigation
    if there is one and report the argument under SPEC QUESTIONS for the director.

You may write inside ${REPO}/Sunturn/ except SourceAssets/, Source/Sunturn/Core/ and Content/Python/;
${REPO}/native/ue_stubs/ and ${REPO}/native/mock_compile.sh; the two facts files; and the one appended entry in
native/INTEGRATION_NOTES.md. Scratch: /tmp/sunturn-fixcpp/.

After fixing:
- run native/mock_compile.sh until every shell file passes in every compiler and mode and the UHT-ish lint and the
  name-collision check are clean; run its --selftest;
- run /opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py (it must stay green; you did not touch
  Python, this guards the shared facts files);
- re-read every file you touched once more as MSVC and as UHT.

FINDINGS (JSON):
${findings_json}

REPORT OF THE PYTHON FIXER:
${py_report}

Final answer (plain text, with exactly these headings):
DISPOSITIONS - one line per finding id: fixed / rejected + why.
MOCK COMPILE - the final PASS/FAIL table and the selftest result.
PYTHON TESTS - the summary line.
FACTS CHANGES - every entry added or corrected, with its evidence.
FILES CHANGED - list.
UNSURE DEPENDENCIES - each with its in-code fallback and what the owner would see if it fails.
SPEC QUESTIONS - or "none".
REMAINING RISKS - ranked by likelihood on the owner's machine.
`
}

function gate_prompt(findings_json, py_report, cpp_report, round) {
  return PREAMBLE + `
## Your task: RELEASE GATE (round ${round}) - independent re-verification of the fixed tree. You change no code.

Colleagues have just applied fixes (the Python setup package first, then the C++ shell) for the findings of a
stub-header mock compile and adversarial reviews. Before the owner spends an evening installing a 100 GB engine to
build this, you decide whether the tree is fit to hand over. Be the reviewer you would want before a launch with no
second chance: assume the fixes are wrong or incomplete until shown otherwise.

Inputs: the findings and the fix reports are below. Commit ${BASE} predates all of this work, so
"git diff ${BASE} --name-status" and "git diff ${BASE} -- <path>" show exactly what the harness author and the
fixers changed (files created since the director's last snapshot are still untracked: "git status --short" lists
them, read those directly).

Do, in this order:
1. Re-run everything yourself and quote the summary lines: native/mock_compile.sh (and --selftest), and
   /opt/sunturn/venv/bin/python pipeline/tests/test_setup.py.
2. Audit the harness for honesty. Pick 20 engine members the shell uses, spread over at least 10 classes, and check
   the stub declaration against the facts JSON and (for VERIFIED ones) against Epic's Python reference page. Look
   for stubs that were loosened to make the shell pass: catch-all templates, variadic "accept anything" overloads,
   implicit conversions Unreal does not have, headers that include far more than the real ones, facts entries added
   without evidence. Run five mutations of your own on copies under /tmp (never touch the repo's files) that differ
   from the ones in native/ue_stubs/selftest.sh.
3. For every finding marked fixed: open the code and confirm the fix is real, complete and correct, and that it
   introduced nothing new (new engine API -> check it; new locals -> shadowing; new includes -> right header and
   module). For every finding marked rejected: decide whether the rejection holds.
4. Fresh-eyes pass over the whole diff as UHT, then as MSVC, then as the engine at runtime on the first
   Play-in-Editor, then as the Unreal Python interpreter on the first editor launch. Read the final
   Sunturn.uproject, Build.cs, both Target.cs files and the three ini files in full.
5. Cross-check the contract between the two halves on the final tree: gen_manifest.json as written by
   Content/Python/sunturn_setup versus as read by Shell/SunturnAssetLibrary.cpp, field by field and type by type;
   and every path, log and file name the on-screen messages mention versus what the code really writes.
6. Write ${REPO}/docs/SHELL_PROBE_STATUS.md (English; overwrite it if it exists) describing the tree as it is now:
   what the probe is and what the owner should see (keys, on-screen elements, the reference picture
   previews/assets/cal/cal_scene_expected.jpg); what was verified here and exactly how (commands); what could NOT
   be verified; the remaining known risks ranked by likelihood, each with the symptom the owner would see and the
   fix we would apply; and exactly what the owner should send back (screenshots, Sunturn/Saved/SunturnDiagnostics.txt,
   Sunturn/Saved/Logs/SunturnSetup.log, and the build log or the first compiler error if the build fails).

You may write only ${REPO}/docs/SHELL_PROBE_STATUS.md and /tmp/sunturn-gate/.

FINDINGS THAT WERE TO BE FIXED (JSON):
${findings_json}

PYTHON FIX REPORT:
${py_report}

C++ FIX REPORT:
${cpp_report}

Final answer (structured output): verdict "ship" or "fix-needed" (say "fix-needed" only if at least one blocker or
major finding with high or medium confidence remains); summary (what you re-ran, the summary lines, what convinced
you, what still worries you); findings = everything still wrong or newly wrong, with the same fields the reviewers
used (file, line, severity, title, detail, fix, confidence, owner).
`
}

// ------------------------------------------------------------------ Guide prompts
function guide_prompt(research) {
  return `
You are writing for one reader: the owner of SUNTURN (Gündöndü), a Turkish speaker who has never used Unreal
Engine, is on Windows 11, has Visual Studio 2022 installed (version and workloads unknown) and does not have Unreal
Engine yet. They are not a programmer. They are patient and motivated, and every unclear sentence costs them an
evening. Repository root here: ${REPO}; on GitHub: TradersEntertainment/myfirst2dgame, branch
claude/quirky-pascal-11u958.

Context to absorb first: ${REPO}/HANDOFF.md (sections 2 and 4 step 1), ${REPO}/docs/TECH_SPEC.md sections 0 and 9,
${REPO}/docs/SETUP_SCRIPT.md, ${REPO}/docs/handoff/reports/shell__shell_cpp-probe.md and
shell__assets_calibration.md, the picture ${REPO}/previews/assets/cal/cal_scene_expected.jpg (look at it),
${REPO}/Sunturn/Sunturn.uproject, ${REPO}/Sunturn/Config/*.ini, ${REPO}/Sunturn/Content/Sunturn/Data/probe.json,
and in the shell source (${REPO}/Sunturn/Source/Sunturn/Shell/) at least SunturnPlayerController.cpp,
SunturnDirector.cpp, SunturnDiagnostics.cpp, SunturnProbeUi.cpp and SunturnHUD.cpp, so that every key, on-screen
text, file name and log path you mention is what the code really does. If ${REPO}/docs/SHELL_PROBE_STATUS.md
exists, read it too (a colleague may be writing it right now; do not wait for it). Never run state-changing git
commands.

Honesty is part of the job: this project has NEVER been compiled by a real Unreal Engine. It was checked here with
a mock compile and reviews only. The first build may well fail; that is expected, costs nothing but a message, and
the guide must say so up front in a calm, encouraging way, and make "what to send back when it fails" as easy as
"what to send back when it works".

### Deliver
1. ${REPO}/docs/KURULUM.md - the setup guide, in Turkish (natural, warm, plain; the "sen" form; no jargon without a
   five-word explanation; UI labels exactly as they appear on screen in English, in bold, with the Turkish meaning
   in parentheses the first time). End with a short English recap section ("English summary", about 15 lines).
   Structure:
   0. Bu rehber ne işe yarar, ne kadar sürer (your own time versus waiting time), and what "the probe" is: not the
      game yet, but a test scene that proves the engine, the import and the picture work on your PC.
   1. Gerekenler: Windows 11, disk space, GPU / RAM expectations, an Epic Games account, a GitHub account with
      access to the repository.
   2. Unreal Engine 5.8'i kurmak (Epic Games Launcher): step by step, which options to untick to save disk, how
      long it takes.
   3. Visual Studio 2022'yi hazırlamak: how to check and update the version, exactly which workloads and
      components to tick in the Visual Studio Installer.
   4. Projeyi bilgisayara almak: the GitHub Desktop route first (and how to update later), plain git as the
      alternative; WHERE to put it (a short ASCII path such as C:\\Sunturn - not Desktop, not Documents, not
      OneDrive, no Turkish letters or spaces in the path) and why.
   5. Derlemek (building): the primary route should be the one with the fewest ways to get stuck and the best
      failure evidence - see "Build helper" below; the Visual Studio route as the alternative.
   6. İlk açılış: what happens by itself (shader compilation, the automatic import by the setup script, how long,
      how to see that it finished: the summary line in the Output Log and in Saved/Logs/SunturnSetup.log), and what
      NOT to do meanwhile.
   7. Oynat (Play): how to start, click into the picture first, the keys (walk, hurry, turn the hour, F1 / F2 / F5 /
      F9), what you should see - describe the probe scene concretely and point to
      previews/assets/cal/cal_scene_expected.jpg as the comparison picture (positions and sizes matter; the
      lighting will differ).
   8. Bana ne göndereceksin: a numbered checklist with full paths - the screenshot(s) (say exactly when to take
      them: one in daylight right after start, one after turning the hour to night),
      Sunturn\\Saved\\SunturnDiagnostics.txt, Sunturn\\Saved\\Logs\\SunturnSetup.log, and if the build failed: the
      build log file or the first error. How to attach files to the Claude chat.
   9. Takılırsan: a troubleshooting table (symptom -> what it means -> what to do) covering at least: the engine
      version prompt, the "missing modules / rebuild" dialog, a failed build, the editor opens but Play shows black
      / pink boxes / no text, keys do nothing, the picture turns wireframe or flat after a function key, the
      on-screen "import has not run" note, SunturnSetup.log missing, .ogg sounds not imported, a very low frame rate
      (F2 quality, -SunturnSafe).
   10. Sonraki sefer güncellemek: pull, rebuild, reopen.
   11. İsteğe bağlı - bilgisayarını Claude'a bağlamak: one short paragraph. Facts: this Claude session runs in the
       cloud and cannot reach the PC by itself. If the owner installs the Claude Desktop app on the PC and shares
       the project folder under Settings -> Claude Code -> Remote Control (that page may not offer a way to add
       folders in every version), or runs "claude remote-control" in a terminal inside the project folder, Claude
       can ask to use that folder and then compile, run and read logs on the PC itself, which removes most of the
       back-and-forth. It may still not work from a cloud session; the manual route in this guide always works. Do
       not promise more than this.
2. Build helper: ${REPO}/Sunturn/Derle.bat - a small, robust Windows batch file the owner double-clicks. It must:
   work from any location (use %~dp0); find the engine (default C:\\Program Files\\Epic Games\\UE_5.8; then the
   same two folder shapes "Program Files\\Epic Games\\UE_5.8" and "Epic Games\\UE_5.8" on other drive letters; use
   the launcher's registry key or LauncherInstalled.dat only if the research notes confirm a reliable way;
   otherwise print a clear message telling the owner to open the file in Notepad and edit ONE clearly marked line);
   run "<engine>\\Engine\\Build\\BatchFiles\\Build.bat" SunturnEditor Win64 Development
   -Project="<this folder>\\Sunturn.uproject" -WaitMutex ; save ALL of the build output to
   <this folder>\\Saved\\Logs\\SunturnBuild.log (create the folder first) and also show it in the window if that
   can be done without losing Build.bat's exit code (the exit code of Build.bat alone must decide success or
   failure - a pipe into another program hides it); finish with one big clear line - BASARILI (success: now
   double-click Sunturn.uproject) or HATA (failure: send the file SunturnBuild.log) - and "pause" so the window
   stays open. Constraints: pure ASCII content (write the Turkish messages without ç ğ ı ö ş ü so that no code
   page can garble them), CRLF line endings, no PowerShell dependency unless you are certain it is harmless, every
   path quoted, no delayed-expansion pitfalls with "!" in paths, nothing is ever deleted. You cannot run it here:
   read it three times as cmd.exe would, and keep it short. Also create ${REPO}/.gitattributes containing exactly
   the rule that keeps .bat files CRLF on checkout ("*.bat text eol=crlf"), and make sure the file you write has
   CRLF endings on disk.
3. Nothing else. Do not edit the shell, the Python package, README.md or HANDOFF.md.

Use these research notes (collected today by a colleague; each fact is tagged with how sure it is). Where a fact
is only REPORTED or FROM MEMORY, phrase the step so the owner is not stuck if the screen looks different ("...
adında ya da ona benzer bir seçenek"), and never invent a menu name.

RESEARCH NOTES:
${research}

Final answer: the list of files written, every place where you had to guess (with what the owner will see if the
guess is wrong), and the three steps you think are most likely to go wrong for a beginner.
`
}

function guide_review_prompt(research) {
  return `
You are the last check before a Turkish-speaking beginner follows ${REPO}/docs/KURULUM.md to install Unreal Engine
5.8, build the SUNTURN probe on Windows 11 with Visual Studio 2022, and send back diagnostics. They have never used
Unreal and are not a programmer. If the guide is wrong or vague at any step they are stuck for a day. Never run
state-changing git commands.

Do three passes, then FIX the guide yourself (you may edit ${REPO}/docs/KURULUM.md, ${REPO}/Sunturn/Derle.bat and
${REPO}/.gitattributes; nothing else):
1. Beginner walkthrough. Read the guide top to bottom as that person, executing each step in your head. At every
   step ask: do I know exactly what to click or type? what do I see if it worked? what do I do if I see something
   else? is anything assumed that I was never told (an account, a restart, administrator rights, 150 GB of free
   disk, which window I am in)? Is the order right (Visual Studio components before the first build, the engine
   installed before the .uproject is double-clicked)? Is the Turkish natural, warm and free of unexplained jargon?
2. Truth check against the repository as it is NOW (fixes that landed after the first draft may have changed
   things). Verify every concrete claim: file and folder paths; the branch name (claude/quirky-pascal-11u958); key
   bindings and what each key does (read Sunturn/Source/Sunturn/Shell/SunturnPlayerController.cpp,
   SunturnDirector.cpp, SunturnDiagnostics.cpp, SunturnProbeUi.cpp and Sunturn/Config/DefaultInput.ini); on-screen
   texts; log file names and locations (Sunturn/Content/Python/sunturn_setup/config.py and log.py); the summary
   line of the setup script; what F9 writes and where; the EngineAssociation in Sunturn/Sunturn.uproject; and what
   docs/SHELL_PROBE_STATUS.md says the owner should send back. Verify the research-backed claims against the
   research notes below, and present nothing as certain that the notes call REPORTED or FROM MEMORY.
3. Derle.bat as cmd.exe: trace it line by line for a project at C:\\Sunturn\\myfirst2dgame\\Sunturn, for a project
   path that contains a space, and for an engine installed on D:. Check quoting, %~dp0 with its trailing backslash,
   errorlevel handling (the exit code of Build.bat must decide BASARILI / HATA), that the log really contains the
   compiler output, that the window stays open, CRLF line endings on disk (file Sunturn/Derle.bat; od -c | head)
   and ASCII only (LC_ALL=C grep -nP '[^\\x00-\\x7F]' Sunturn/Derle.bat must print nothing).
Then apply your corrections directly, keeping the guide's structure and voice.

RESEARCH NOTES:
${research}

Final answer: what you changed and why (grouped: walkthrough / truth check / batch file), anything you could not
verify, and a short honest verdict on how likely a beginner is to get from zero to the running probe on the first
try with this guide.
`
}

// ------------------------------------------------------------------ helpers
async function agent_retry(prompt, opts) {
  const first = await agent(prompt, opts)
  if (first) return first
  log(`${opts.label} returned nothing; retrying once`)
  return await agent(
    prompt + '\n\nNOTE: a previous attempt at this exact task died before reporting. It may have left partial work on disk inside your allowed paths: inspect what exists, keep what is sound, and finish the task.',
    { ...opts, label: `${opts.label} (retry)` }
  )
}

function norm_owner(f, source) {
  const o = String(f.owner || '').toLowerCase().trim()
  if (['cpp', 'python', 'both', 'core', 'docs'].includes(o)) return o
  return source === 'setup' ? 'python' : 'cpp'
}

function tag(list, prefix) {
  return list.map((f, i) => ({ id: prefix + String(i + 1).padStart(2, '0'), ...f }))
}

const is_py = f => f.owner === 'python' || f.owner === 'both'
const is_cpp = f => f.owner !== 'python'

async function fix_round(findings, round, note_py, note_cpp) {
  const py_list = findings.filter(is_py)
  const cpp_list = findings.filter(is_cpp)
  let py_report = 'No findings were addressed to the Python package in this round; it was not changed. Read Sunturn/Content/Python/sunturn_setup/manifest.py and discover.py yourself for the manifest contract.'
  if (py_list.length) {
    py_report = await agent_retry(fix_py_prompt(JSON.stringify(py_list, null, 1), note_py),
      { label: `fix:python-r${round}`, phase: 'Fix', model: OPUS })
      || `THE PYTHON FIXER FAILED TO REPORT. Inspect "git diff ${BASE} -- Sunturn/Content/Python pipeline/tests" to see what it changed, and read manifest.py / discover.py for the manifest contract.`
  }
  let cpp_report = 'No findings were addressed to the C++ shell in this round; it was not changed.'
  if (cpp_list.length) {
    // A very long list is split so that one engineer never has to hold everything at once.
    const heavy = cpp_list.filter(f => f.severity !== 'minor')
    const light = cpp_list.filter(f => f.severity === 'minor')
    if (cpp_list.length > 45 && heavy.length && light.length) {
      log(`C++ fix split in two passes: ${heavy.length} blocker/major findings, then ${light.length} minor ones`)
      const a = await agent_retry(fix_cpp_prompt(JSON.stringify(heavy, null, 1), py_report, note_cpp),
        { label: `fix:cpp-r${round}-a`, phase: 'Fix', model: OPUS }) || 'THE FIRST C++ FIX PASS FAILED TO REPORT.'
      const b = await agent_retry(fix_cpp_prompt(JSON.stringify(light, null, 1), py_report,
        note_cpp + '\nA colleague has just finished a first C++ pass over the blocker and major findings; their report follows. Build on their tree, do not undo their work.\nFIRST PASS REPORT:\n' + a),
        { label: `fix:cpp-r${round}-b`, phase: 'Fix', model: OPUS }) || 'THE SECOND C++ FIX PASS FAILED TO REPORT.'
      cpp_report = 'FIRST PASS (blocker + major):\n' + a + '\n\nSECOND PASS (minor):\n' + b
    } else {
      cpp_report = await agent_retry(fix_cpp_prompt(JSON.stringify(cpp_list, null, 1), py_report, note_cpp),
        { label: `fix:cpp-r${round}`, phase: 'Fix', model: OPUS })
        || `THE C++ FIXER FAILED TO REPORT. Inspect "git status --short" and "git diff ${BASE} -- Sunturn/Source Sunturn/Config" to see what it changed.`
    }
  }
  return { py_report, cpp_report, py_count: py_list.length, cpp_count: cpp_list.length }
}

// ================================================================== run
phase('Verify')
log('Mock compile, three adversarial reviews and toolchain research (two agents at a time)')
const verify = await parallel([
  () => agent_retry(STUBS_PROMPT, { label: 'verify:mock-compile', phase: 'Verify', model: OPUS, schema: FINDINGS_SCHEMA }),
  ...LENSES.map(l => () =>
    agent(l.prompt, { label: `review:${l.key}`, phase: 'Verify', model: OPUS, schema: FINDINGS_SCHEMA })
      .then(r => (r ? { lens: l.key, ...r } : null))),
  () => agent(RESEARCH_PROMPT, { label: 'research:toolchain', phase: 'Verify', model: OPUS, effort: 'high' }),
])
const stubs = verify[0]
const reviews = verify.slice(1, 1 + LENSES.length).filter(Boolean)
const research = verify[1 + LENSES.length]
  || 'RESEARCH FAILED: no notes are available. Phrase every step conservatively, rely only on what you can confirm yourself with a web search, and say plainly what is unverified.'
const missing = LENSES.map(l => l.key).filter(k => !reviews.some(r => r.lens === k))
if (!stubs) log('WARNING: the mock-compile agent produced no result, even after a retry')
if (missing.length) log(`WARNING: review lens(es) without a result: ${missing.join(', ')}`)

const raw = []
if (stubs) for (const f of stubs.findings || []) raw.push({ source: 'mock-compile', ...f, owner: norm_owner(f, 'mock-compile') })
for (const r of reviews) for (const f of r.findings || []) raw.push({ source: r.lens, ...f, owner: norm_owner(f, r.lens) })
const all = tag(raw, 'F')
const count = sev => all.filter(f => f.severity === sev).length
log(`${all.length} findings collected: ${count('blocker')} blocker, ${count('major')} major, ${count('minor')} minor`)

phase('Fix')
const r1 = await fix_round(all, 1, '', '')

phase('Gate')
log('Independent release gate on the fixed tree; the setup guide is drafted in parallel')
const [gate1, guide_draft] = await parallel([
  () => agent_retry(gate_prompt(JSON.stringify(all, null, 1), r1.py_report, r1.cpp_report, 1),
    { label: 'gate:round-1', phase: 'Gate', model: OPUS, schema: GATE_SCHEMA }),
  () => agent(guide_prompt(research), { label: 'guide:write', phase: 'Guide', model: OPUS }),
])

let gate = gate1
let r2 = null
let gate2 = null
if (gate1 && String(gate1.verdict).toLowerCase().includes('fix') && (gate1.findings || []).length) {
  const rem = tag((gate1.findings || []).map(f => ({ source: 'gate-1', ...f, owner: norm_owner(f, 'gate') })), 'G')
  log(`Gate says fix-needed: ${rem.length} findings remain; running one more fix round`)
  const note = 'ROUND 2. An independent release gate re-verified the tree after the first fix pass and found the problems below. Everything else stands: touch nothing that is not needed for these findings.'
  phase('Fix')
  r2 = await fix_round(rem, 2, note, note)
  phase('Gate')
  gate2 = await agent_retry(gate_prompt(JSON.stringify(rem, null, 1), r2.py_report, r2.cpp_report, 2),
    { label: 'gate:round-2', phase: 'Gate', model: OPUS, schema: GATE_SCHEMA })
  if (gate2) gate = gate2
  else log('WARNING: the second gate produced no result; the first gate verdict is the last word we have')
} else if (!gate1) {
  log('WARNING: the release gate produced no result, even after a retry')
}

phase('Guide')
const guide_review = await agent(guide_review_prompt(research), { label: 'guide:beginner-walkthrough', phase: 'Guide', model: OPUS })

return {
  findings_total: all.length,
  findings_by_severity: { blocker: count('blocker'), major: count('major'), minor: count('minor') },
  findings_by_source: all.reduce((m, f) => { m[f.source] = (m[f.source] || 0) + 1; return m }, {}),
  missing_lenses: missing,
  mock_compile: stubs ? { summary: stubs.summary, table: stubs.table } : null,
  review_summaries: reviews.map(r => ({ lens: r.lens, summary: r.summary, count: (r.findings || []).length })),
  findings: all.map(f => ({ id: f.id, source: f.source, owner: f.owner, severity: f.severity, confidence: f.confidence, file: f.file, line: f.line, title: f.title })),
  research,
  round1: r1,
  gate1: gate1 ? { verdict: gate1.verdict, summary: gate1.summary, findings: gate1.findings } : null,
  round2: r2,
  gate2: gate2 ? { verdict: gate2.verdict, summary: gate2.summary, findings: gate2.findings } : null,
  final_verdict: gate ? gate.verdict : 'unknown (gate did not report)',
  guide_draft,
  guide_review,
}
