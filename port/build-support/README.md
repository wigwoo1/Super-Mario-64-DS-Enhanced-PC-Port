# Native data link metadata

These files contain symbol names, aliases and compiler declarations, without
ROM payload bytes. They seed the indirect data link closure on a fresh source
checkout. CMake retains an existing local history/cache when one is present.

`pc_link_data.json` records the native/ROM symbol spellings requested by the
current closure. `pc-game-link-requests.txt` contains only the relevant compiler
declarations from past unresolved-symbol diagnostics, with machine paths removed.

The actual data is regenerated privately from the user's own cartridge dump.
When the closure grows, update these metadata lists from a successfully linked
development build, review them, and verify a fresh local generation/relink.

December 7 update: the symbolic lists include the clock, seesaw/lift, Docks,
pyramid and Eyerok dependencies used by the verified Eyerok reconstruction.
The subsequent native Pokey integration adds one code object and no new
indirect data dependencies: all 5,424 aliases and 3,321 unresolved-symbol
declarations remain unchanged. Only names/declarations are included here.
Earlier intermittent `smoke_scene_clock` failures remain unresolved despite
later focused passes. Each downloadable kit still requires its own fresh-folder
reconstruction and runtime acceptance; unchanged symbol metadata alone does
not certify a new build kit.
