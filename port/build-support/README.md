# Native data link metadata

These files contain symbol names, aliases and compiler declarations, without
ROM payload bytes. They seed the indirect data link closure on a fresh source
checkout. CMake retains an existing local history/cache when one is present.

December 29 Trampoline Terror update: all 5,456 symbol aliases and 3,337
compiler declarations remain identical to the linked development build.
The supplied scene uses the existing native callback, model and capture
bridges. Its spawn configuration and pointer relocations are regenerated
locally from the supported ROM. The reviewed native data audit covers the
scene's five state callbacks, ten sprite references and 24 spawn references.

December 29 Trampoline Time update: all 5,456 symbol aliases and 3,337
compiler declarations were compared with the current linked development build
and remain identical. The additional supplied initializer functions and the
native resource relocation recipes provide the added storage and callbacks.
The generated data objects remain local and regenerate from the supported ROM.

December 29 update: the linked development build has 5,456 symbol aliases
and 3,337 compiler declarations. Eight symbol-name mappings have been added
since the preceding export; all existing mappings and declarations match.
The Coincentration callback descriptors and resource tables are generated
locally from the supplied ROM using the existing minigame data recipes.

December 23 update: 5,448 aliases and 3,337 declarations match the linked
development build. Eight additional aliases identify native clock and actor
table dependencies. Existing aliases and compiler declarations are unchanged.
The kit recipes rebuild the slide box and the identified Chomp, bird, Toad and
tree profile objects locally. The full prebuilt object inventory is still
under review for the next downloadable kit.

December 15 Game Over update: 5,440 aliases and 3,337 declarations include four
additional original ov003 table names from a successfully linked native build.
Existing mappings are unchanged. Glyph pointers and descriptor bytes regenerate
locally in the existing private link-data object. All 30 ROM-derived data objects
stay local. Selected scene/Continue and original-menu Quit/File A reload checks
pass. Selected natural life exhaustion, Continue and Quit checks also pass with
prepared Mario saves. D-pad/stick and A/B navigation passed synthetic UI-key
tests; physical controllers remain unverified. This support refresh does not certify
a newly reconstructed kit. See native-game-over-integration-2026-12-15.txt in docs.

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
