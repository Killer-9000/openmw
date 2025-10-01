#########
Profiling
#########

This page describes the built in profiling tools and the best practices to
using them. Profiling is helpful to get an idea of how the engine works and to
troubleshoot performance issues with specific systems or mods. 

If you have come to this page because you were asked to include profiling
output in a bug report, the simple way is this: Press ``F3`` three times and
``F4`` once to show the most useful output, then take a screenshot.

For the full explanation, read on below.

OpenSceneGraph profiler
=======================

The ``F3`` key cycles between a combination of different profiling panels. These are, in order:

* FPS counter
* Profiler
* Camera statistics
 * Scene statistics

To display all panels up to the *n*-th one from the above list, press the key
*n* times. To remove all output from the screen, press ``F3`` until all panels
are visible then press it once more.

FPS count
---------

FPS (Frames per second) count should be self explanatory. Some users prefer to
play with the FPS counter enabled.

Profiler
--------

The profiler shows how long in milliseconds the different components of the
frame update have taken.

Let's start with the meaning of the colored phases:

* green: Update Runs the update callback for each node in the scene graph.
  OpenMW uses these callbacks for animations, for example. * cyan: Cull:
  Culling refers to discarding off-screen objects then passing the actually
  visible ones on to the render queue. OpenMW additionally uses this phase for
  any tasks that need doing for each visible object, e.g. updating its
  animations and lights.
* yellow Draw: Submits the OpenGL calls collected by the Cull phase to your
  graphics driver. The Draw phase runs in a separate thread, so don't be
  surprised if its bar overlaps the other bars.
* orange: GPU: This final stage represents the actual rendering as it happens
  on your graphics card. The process is mostly a black box, but thanks to
  inserting a timer we can see when it starts and ends.

The white bars on the other hand measure non-rendering, OpenMW-specific game
logic:

* Script (MWScript): Executes scripts attached to game objects or global
  scripts.
* Mechanics (MWMechanics): Updates actor AI, spells and animations.
* Physics (MWWorld): Updates the world; the most costly portion of this is
  usually the collision detection for actor movements.

Conclusions
~~~~~~~~~~~

If one of these phases appears completely out of whack, that should give you an
idea as to how to improve the performance. For example, excessive Physics
calculations are often related to mods using overly complex collision geometry
or poorly placed NPCs that intersect with their environment. You may want to
use the 'disable' console command to find the offending object(s).

The profiler will also give you an idea if your game is CPU limited or GPU
limited. If you notice the **GPU** thread is
idle some or most of the time, that means your frame rate is limited by your
CPU. For a game like Morrowind, this is normal, and nothing to worry about. If
you feel like stressing your system more, you can turn up the resolution,
enable anti-aliasing, per-pixel lighting, or install high-res textures. As long
as you are still CPU limited overall, these features will not reduce your frame
rate at all.

Camera statistics
-----------------

This panel shows the count of different types of scene graph objects contained
in the current view. These counters can be a good indication of how optimized
your visual assets are because you want to keep the number of Drawables and
State Graphs as low as possible. Consider reusing textures and materials so
that meshes can be combined together for more efficient rendering. The original
game with its massive number of different textures is unfortunately not a very
good example of this. Using too many lights in a scene can also prevent state
sharing and hence reduce performance. Tip: select an object in the console and
type ``showSceneGraph`` to see what the optimizer made of it.

Scene statistics
----------------

Similar to the Camera statistics, but for the whole scene, including off-screen
objects.

**This panel causes a big performance hit while enabled, so do not leave it on if you are investigating the frame rate!**

Resource statistics
===================

This OpenMW-specific panel, toggled with the F4 key, can be useful to see the
effects of different `preloading settings </docs/source/reference/modding/cells>`_ or to investigate
why you might be experiencing stutters, hickups or whatever else you want to
call a momentary reduction in frame rate.

The *WorkThread* counter will flip to 1 while preloading is happening, and the
other numbers show how many of each type of resource are currently (pre)loaded.

The *Composite* counter is only active if
`distant terrain </docs/source/reference/modding/settings/terrain>`_
is enabled, and refers to distant terrain textures that have
yet to be rendered. Depending on your system, you might notice stuttering if
you abruptly turn the camera while this counter is not down to 0 yet. If this
bothers you, try reducing the
`target framerate </docs/source/reference/modding/settings/cells>`_.

Physics profiler
================

If you determined that Physics are a bottleneck, you may want to press the
``F10`` key to bring up the Bullet Physics profiler. The output will probably
not make any sense if you're not familiar with Bullet, so it will not be
explained here.

Log / config files
==================

Although not technically a profiling tool, the ``openmw.log`` file should
be mentioned here because it is often overlooked and any errors displayed
therein may be connected to performance problems. This especially applies to
errors that continuously print every frame because the error printing itself
can be costly.

Likewise, if you have manually tweaked your ``settings.cfg``, then try to revert it
to the default to see if that helps because many of its advanced options can
easily wreck the frame rate if used improperly.

Reproducibility
===============

Once you have located a performance issue, you will probably want to make some
changes and see how much of a difference those changes make.

In the interest of accuracy, there are a few things you could do to ensure
comparable results on subsequent runs.

For example, you might want to profile with a saved game instead of a fresh
game from ``--skip-menu``. This is because the number of actors in the scene
depends on random creature spawns, and starting a new game would randomize
those anew.

You can also use the ``ToggleAi`` console command to stop actors from randomly
wandering around. Walking actors are more costly to process than idle ones, so
disabling this alleviates randomness from the profiling results.

