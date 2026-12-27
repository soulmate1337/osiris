# Cloak physics

Goal: the cloaks of the characters move like cloth (swing, wind, inertia, no going through the legs).
Only the cloak. The movement of the characters themselves stays as it is. The engine is not replaced.

Status 2026-12-27: steps 1 and 2 are built (`TachyonCloak.cpp`), step 3 is not. Tested in the test program
with the six character models, and with all mounts (standing; the buffalo also running). The user saw the first version in the game: stiff while riding. Fixed since, and the user is happy with it.

## How it works

- `CTachyonObject::ApplyCloak` runs after GetFrameMatrix in both ApplyMatrix functions. `CTCloak` (one per object,
  made when a cloak is drawn first) finds the chain by the weights of the mesh and the legs by the shape of
  the skeleton; no bone numbers in the code. Every point is pulled to the animation, with gravity, air, wind, a
  limit on the bend and on how far it may sink or rise against the animation.
- The time comes from CalcTick (`m_dwCloakTick`), so it steps once per frame; a repeated ApplyMatrix gets
  the same result. Steps are 1/60 s at most and end exactly at the picture: a fixed step would stutter.
- The body is six capsules (thighs, shins, pelvis, back). A push goes along the outer face of the cloth. Where the
  animation itself is as close, nothing is pushed.
- Points are relative to the root of the chain: far out in the world a FLOAT is too coarse for speeds.
- Starts anew after 250 ms without a picture or a jump of 3 m. Fades out from 35 to 40 m.
- Only inside BeginWorldFX: with the new look off, with D3D9 and in the windows of the user interface the cloak
  keeps the animation. The wind is `LeafWind`, none in houses. The ground is the terrain only.
- **Mounts.** The rider is drawn as equipment of the mount; `m_pCARRIER` is the mount while that happens. `InitSaddle` looks
  up the skin of the mount behind the rider once (a grid of the highest points, each tied to up to four bones),
  `CalcSaddle` moves it with the mount every picture, `Drape` lays the animation on it, `Collide` keeps the cloth above.
  The saddle has its own constants (`vRIDE` in `Apply`; `vWALK` on foot).
- `RenderTOBJ` draws the own character a second time at the end of the picture. For a rider that was at the origin of the
  world: it looked like a teleport and reset the cloak in every picture. A jump without time is ignored now, and
  the second drawing is left out for riders.
- Not handled: weapons on the back, one chain means no folds across the width.
- The constants to tune are at the top of `TachyonCloak.cpp`. About 9 us per cloak and frame.

## What a cloak is in this game

- Equipment slot `ES_BACK`, clothing kind `ID_CLK_BACK` (0x557E) of the character's object
  (`m_OBJ.m_mapCLK`). `ID_CLK_MANTLE` (0x5583) is not used by any character model.
- The meshes are coarse: 67 to 258 vertices, 1 or 2 parts. They are skinned like the body.
- **The cloak already has bones of its own.** Every one of the first six character models has a chain of
  three or four that hangs from the upper back, with an end bone behind it. The largest part of the weights
  (shoulders, collar) sits on the chest bone. Found with `BONES=<n>` in the test program:

  | Model | Bones | Chest bone | Cloak chain with weights |
  |---|---|---|---|
  | 0 `000f56a4` | 131 | 65 | 114, 115, 116, 117 (118 is the end) |
  | 1 `000f56a5` | 132 | 66 | 115, 116, 117, 118 (119 is the end) |
  | 2 `000f56a6` | 124 | 52 | 59, 60, 61, 62 (63 is the end) |
  | 3 `000f56a7` | 138 | 56 | 121, 122, 123, 124 |
  | 4, 5 `000f56a8/9` | 111 | 50 | 95, 96, 97 (98 is the end) |

  Do not hard-code these: take the bones that carry weights of the `ID_CLK_BACK` meshes and form a
  chain below the chest bone. Characters 6 to 11 of the list have no meshes of this kind.
- One chain means swinging as a whole. Folds across the width need more than the bones (step 3).
- Models are measured in meters, y is up, the back is +z in the rest pose.

## Where it hooks in

- `CTachyonAnimation::GetFrameMatrix` (TachyonAnimation.cpp) fills `m_pBone[]`; bone *i* is `m_pBone[i + 1]`,
  [0] is the world matrix. The tree is `m_pTREE[]` (`m_bINDEX`, `m_bParentPOS` and `m_bParentROT`, both + 1),
  the rest pose `m_pBones[]`.
- `CTachyonObject::ApplyMatrix` (TachyonObject.cpp) calls it and hands the matrices to the device.
  `CTClientObjBase` overrides it for a second action on the upper body. The simulation belongs **between
  GetFrameMatrix and the SetTransform calls, in both**.
- ApplyMatrix can run more than once per frame. Step the simulation by time, once per frame, and only
  apply its result otherwise.
- Changed bone matrices carry over by themselves to the refined mesh, the shadow and the motion
  vectors of the edge smoothing: all of them use the world matrices of the draw call
  (`GetMotion`, `SubmitShadow` in TRenderBGFX.cpp).
- `CTachyonAnimation` is shared by all characters. State belongs to the object (`CTachyonObject`).
- Ground height: `GetHeight` of the map. The wind of the leaves and the grass: `GetWind` in
  TRenderBGFX.cpp and `m_fLeafWind` in TPostFX.h; the cloak should blow the same way.

## Suggested steps

1. **Swinging chain.** Verlet or spring points at the chain bones, in world space, fixed step (about 60 Hz,
   at most a few steps per frame). The animated pose is the target it is pulled to, so attacks and
   sitting keep their look. Gravity, inertia from walking and turning, damping, length kept.
   Turn the points back into rotations of the bones, position from the parent.
2. **Collision and wind.** Capsules from the thigh, shin, pelvis and chest bones, the ground, a limit on
   the angle. Light wind with gusts, more while running or riding.
3. **Folds**, only if step 1 and 2 look too stiff: a small cloth grid that moves the vertices of the refined mesh
   (`CTRefine` in TGeoFX.h, `SetRefinedBody` in TRenderBGFX.cpp). Much more work.

Mind these cases: teleport and map change (reset when it moved more than about 3 m), first frame, long
pauses, mounts, death, cloak changed or hidden, weapons on the back, model scale, characters far
away (off beyond about 40 m) and crowds. Setting: `CloakPhysics=1` in `Game/GraphicsPoC.ini` and
`GraphicsPoC.normal.ini`, 0 is the game's own animation. The game must look as before with 0.

## Test program (local only, `build/viewer`, not in git)

Draws the real game data without login. Run it with `build/viewer/ga` as the working folder (a copy of the
game data), never in `Game`, and never two at once in the same copy.

- `mt.ps1` builds the engine into `build/viewer/mt`, then `v/bmt.ps1` builds `v/viewmt.exe`.
- `viewmt.exe "<out folder>/" 2 <views file>` writes one picture per view. A line of the views file: name, x, z,
  yaw, distance, pitch.
- Two figures from behind with their cloaks, tested, from `build/viewer/ga` in Git Bash (`V` is the full path of
  `build/viewer/v` in the form `D:/...`):
  `PLAYERS=0 CNT=4 PICK=3 KMAX=0x557f TURN=3.4 SETTLE=60 TCLIENT_GRAPHICS_INI=$V/ln.ini $V/viewmt.exe "$V/cloak_" 2 $V/LFn.txt`
- Environment: `PLAYERS=0 CNT=4 PICK=3` characters, `KMAX=0x557f` clothing kinds that are put on, `TURN` their
  direction, `ACT` which action, `ANIM=1` moves them, `SETTLE` frames before the picture, `TCLIENT_RENDERER=d3d11`,
  `d3d12` or `vulkan`, `TCLIENT_GRAPHICS_INI=<v/ln.ini>`, `PROF=<frames>` ms per frame, `BONES=<n>` skeleton and
  cloak weights.
- `v/rk.sh <name> <ini>`: the same on a mount, from behind and from the side, into `rk_<name>.jpg`. `RIDE=<n>` which of the 140
  mounts (41 is the buffalo), `P` character, `RDBL=1` draws the rider twice like the game does. `RSHEET=1` takes a picture on every mount.
- `v/ck.sh <name> <ini>`: characters stand, run, turn, run back and stop, with numbers (cloth in the legs, sudden jumps).
  `CNT` characters, `CPIC=16` a picture every 16 frames into `v/ck`, `DT` ms per frame, `CACT` action (hex),
  `CSPD` speed, `SWEEP=1` all actions with teleports, `BENCH=1` time. `strip.py` puts the pictures in a row. `v/cl0.ini`
  is the same without the physics. `v/bld.sh` builds the engine and the viewer.
- `v/basan.ps1` and `v/runasan.sh` are the memory check. They need `asan2.ps1` first and a second data copy
  `build/viewer/gb`.
- `sh.py` compiles the relief shaders. `install.sh <date-time>` keeps the symbols in `build/symbols` and puts both
  clients into `Game/PoC64` and `Game/PoC` (as `TClient.new` while the game runs).

Full builds: `Client/build.ps1 -Preset msvc-x64` and `msvc-x86`. The files have mixed line endings: edit them so
that the endings stay. The user starts the game with `Game/Start-Osiris-PoC64.bat`.

## Open from the work before

- The client once ended silently while the character stood still; cause unknown. `client.log` next to the exe
  now tells why it ended.
- `Game/config.ini` and four files in `WEB/public` have changes of the user that are not committed. Leave them.
- `Game/Data/HD` (finer textures, 4.7 GB) is not in git. The game runs without it.
