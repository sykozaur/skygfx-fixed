# SkyGfx 4.2b — community bug fixes by Syko

This is a fork of [aap/skygfx](https://github.com/aap/skygfx) with fixes for open issues of the original project.
All credit for SkyGfx itself goes to **aap**; this fork only adds fixes on top of the official **v4.2b** code.
Published with the author's permission ([aap/skygfx#44](https://github.com/aap/skygfx/issues/44)).

## What is fixed (GTA San Andreas)

| Upstream | Problem | Fix |
|---|---|---|
| [#37](https://github.com/aap/skygfx/issues/37) | Flickering sky / road with the PS2 colour filter on newer GPU drivers | The PS2 filter no longer reads the undefined front-buffer alpha; the first pass is a real replace, alpha comes only from the timecycle. |
| [#26](https://github.com/aap/skygfx/issues/26), [#40](https://github.com/aap/skygfx/issues/40) | Dual pass not applied on custom maps / MatFX models (halo around transparent textures) | Dual pass now also covers the MatFX and skin+MatFX pipelines (`dualPassDefault` / `dualPassPed`), and the debug menu shows the right per-ini value. |
| [PR #43](https://github.com/aap/skygfx/pull/43) | Point lights broken when a limit adjuster moves the PointLights array | Point lights are read through the game code, so a moved array is followed (exports `SkyGfx_FollowsMovedArrays`). |
| [#18](https://github.com/aap/skygfx/issues/18) | Crash in the "You've Had Your Chips" cutscene | Already fixed in the official 4.2b; kept. |

Not fixed yet: [#35](https://github.com/aap/skygfx/issues/35) (missing wet-road reflections).

## Install

1. Install the official SkyGfx 4.2b (or use the release package): `skygfx.asi`, `skygfx1.ini` … `skygfx3.ini`, the `neo` folder and `data/colorcycle.dat`.
2. Replace `skygfx.asi` with the one from the [latest release](../../releases/latest).
3. An ASI loader is needed (for example [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader)).

Each release also has single-fix builds (`skygfx-37.asi`, `skygfx-26-40.asi`, `skygfx-43.asi`) to isolate a fix if something looks wrong.

## Building

The original project needs the RenderWare 3.6 SDK, which is not public. This fork builds without it:
`rebuild/` contains a reproducible Linux build (MSVC through msvc-wine) with clean-room RenderWare compatibility headers (`rebuild/rwcompat`).
See [rebuild/BUILD.md](rebuild/BUILD.md). An unmodified 4.2b built this way behaves like the official binary.

---

## Original readme

![](http://i.imgur.com/RXklRRg.png)

SkyGfx (Sky is name of Renderware for the PS2) brings accurate PS2 graphics to the PC version of San Andreas, Vice City and III (and now Xbox graphics to III and Vice City).

[More information on gtaforums.](http://gtaforums.com/topic/750681-skygfx-ps2-and-xbox-graphics-for-pc/)


----------

How to compile:
Define the RWSDK36 environmental variable or replace it with the path to RWSDK in premake5.lua.
For example: 

    RWSDK36: <some path>\RWSDK\RW36\Graphics\rwsdk\include\d3d9

Use premake to generate a solution.
