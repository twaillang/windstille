[![Build Status](https://travis-ci.org/WindstilleTeam/windstille.svg?branch=master)](https://travis-ci.org/WindstilleTeam/windstille)

Windstille
==========

Windstille is a cinematic platformer in which the player will be
placed in a foreign alien world and has to find its way back into
safety. Windstille is currently available for GNU/Linux and Windows.
Its webpage at which one might find new versions, source code,
artworks and more informations is located at:

* https://github.com/WindstilleTeam/

The latest development version can be obtained by:

* https://github.com/WindstilleTeam/windstille

For informations on how to compile and run Windstille see the file
INSTALL. Windstille makes use of OpenGL so you will need working
hardware 3d support.

Windstille is covered under the GNU GPL 3+, which means that you can copy
and even modify it pretty much as you like, as long as you keep the
copyright headers in place and distribute the source too if you
distribute binaries, see the file COPYING for details.


Hardware Requirements
---------------------

Minimal requirements at which the game will run, albeit not very
smoothly:

 * Geforce2MX
 * 1GHZ Athlon

The game will not work with a MatroxG450 and hasn't been tested with
ATI cards.


Requirements
------------

To compile Windstille you need:

 * OpenAL
 * OpenGL
 * SDL2
 * SDL2_image
 * freetype2
 * libpng
 * physfs
 * boost
 * cmake
 * bison (bison++ will not work)
 * flex
 * gtkmm (for the editor only)
 * gtkglextmm (for the editor only)
 * glm

### Linux

In most cases these will come with your distribution. In Ubuntu 15.04
you can install them with:

    $ sudo apt-get install \
        bison \
        flex \
        libboost-dev \
        libboost-filesystem-dev \
        libboost-signals-dev \
        libboost-thread-dev \
        libfreetype6-dev \
        libphysfs-dev \
        libsdl2-image-dev \
        libsdl2-dev \
        cmake \
        libpng-dev \
        libopenal-dev \
        libgtkmm-2.4-dev \
        libgtkglextmm-x11-1.2-dev \
        libmagick++-dev \
        xcftools \
        libglew1.5-dev \
        libogg-dev \
        libvorbis-dev \
        libglm-dev

### Mac OS X

On Mac OS X it is easiest to install most of the required software
with MacPorts http://www.macports.org/:

    $ sudo port install \
        boost \
        jpeg \
        png \
        freetype \
        libpng \
        libogg \
        libvorbis \
        pkgconfig \
        cmake

SDL and SDL_image should be installed from the official .dmg images:

 * http://www.libsdl.org/download-1.2.php
 * http://www.libsdl.org/projects/SDL_mixer/

Xcftools have to be compiled manually:

 * http://henning.makholm.net/software

The GCC compiler can be obtained by installing Xcode:

 * http://developer.apple.com/technologies/tools/xcode.html


Compilation
-----------

For compilation type:

    mkdir build
    cd build
    cmake ..
    make

Building the editor can be enabled via the `cmake` flag
`-DBUILD_EDITOR=1`. Tests and extras can be build with
`-DBUILD_TESTS=1` and `-DBUILD_EXTRA=1`. Extra verbose warnings are
enabled with `-DWARNINGS=1`.


Running
-------

To run it from inside its source directory use:

 % build/windstille -d build/data/

On Windows the game can also be started with a double-click. It uses the
folder `data` of the current directory, the one next to the `.exe` or
the one in the folder above it, whichever has the levels first.


Recording and Playback
----------------------

Videos need `ffmpeg`, either next to the game or in the `PATH`:

    windstille --record-video film.mp4 LEVELFILE

F5 starts and stops a video while playing; those are saved in the
folder `videos` of the user directory. Videos have 50 frames per second
and the sound of the game. Existing files are never overwritten.

Input can be recorded and played back, which repeats the same moves in
the same level:

    windstille --record input.txt LEVELFILE
    windstille --play input.txt

Together with `--record-video` the game films the playback and quits
when it is over:

    windstille --play input.txt --record-video film.mp4

An input file is plain text and can be written by hand. Each line has
the frame, 50 of which make a second, the button or axis and its new
value:

    windstille-demo 1
    level sectors/trainstation/trainstation.wst
    seed 5489
    75 x-axis 1
    200 x-axis 0
    225 primary-button 1
    230 primary-button 0
    800 end


Level Music
-----------

A level names its music next to its other settings at the top of the
`.wst` file, as a path inside the data directory:

    (music "music/techdemo.ogg")
    (music-loop #t)

The music plays once. With `(music-loop #t)` it starts over whenever it
ends.


Start Position
--------------

A level says where the player starts, in pixels from the top left, next
to its other settings at the top of the `.wst` file:

    (spawnpoint (pos 480 600))

The position is where the feet are. Put it on or a little above a floor,
which is a solid tile or a line of the navigation graph, otherwise the
player falls. Without it the player starts at 300 200 in levels with
tilemaps and at 200 600 in all others.


Level Scripts
-------------

A level can name a Squirrel script that runs when the level starts. It
is looked up in the directory of the level file:

    (init-script "init.nut")

The functions `init()` and `run()` of the script are called in this
order, both are optional. `run()` may wait, objects of the level are
reached by their name:

    function run()
    {
      wait(2);
      objects.lamp.set_active(false);
    }

`set_sector("sectors/bar.wst")` fades out and goes on with another
level, named relative to the data directory. This ends all scripts of
the old level. `quit_session()` fades out and returns to the title
screen.

When the script is missing or fails, the game prints an error and the
level starts without it.


Installation
------------

    make install

Configuration of install location is available via the `cmake` flag
`-DCMAKE_INSTALL_PREFIX:PATH=...` and by passing `DESTDIR=...` to
`make`.


Building with Nix
-----------------

A flake provides the desktop game, editor, GLES validation build, and
cross-platform packaging:

    nix build .#windstille
    nix build .#windstille-editor
    nix build .#windstille-gles2
    nix run .#windstille

Ports (see [PORTS.md](PORTS.md) for details):

| Package | Command |
|---------|---------|
| WebAssembly | `nix build .#windstille-wasm` / `nix run .#windstille-wasm` |
| Android APK | `nix build .#windstille-android` |
| R36S / PortMaster | `nix build .#windstille-r36s` / `.#windstille-r36s-portmaster-zip` |
| Windows (MinGW) | `nix build .#windstille-win64` / `nix run .#windstille-win64` |

Editor is disabled on all port targets (`BUILD_EDITOR=OFF`).
