Working on Windstille
=====================

Code
----

 * Follow [CODINGSTYLE.md](CODINGSTYLE.md).
 * Never add comments to the code. New source files start with the two
   SPDX lines and end with `/* EOF */`, nothing else is commented.
   Comments that are already there stay as they are.
 * Keep changes small and keep the other platforms in
   [PORTS.md](PORTS.md) working.
 * Leave line endings alone; a change that only touches them is noise.


Commits
-------

 * One coherent change per commit, made only once it builds and is
   tested.
 * The subject is `area/type: short description`, at most 72
   characters, for example `build/fix: make xcf2png optional` or
   `music/fix: play level music again`.
 * The body says why the change is needed, what it does and which tests
   were run.
 * Add files by name and look at `git diff --cached --stat` before
   committing.
 * Commits are made in the name of Ingo Ruhnke, without changing the git
   configuration:

       git add <files>
       git -c user.name='Ingo Ruhnke' \
           -c user.email='grumbel@gmail.com' commit -F -

 * Commits written with an AI assistant end with its `Co-Authored-By:`
   line and carry no other trailers or session links.
