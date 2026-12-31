// LETRASOL for MSX1. Built by the Makefile in this folder.
ProjName = "letrasol";
ProjModules = ["src/main", "src/screens", "src/board", "src/video", "src/scene", "src/logo", "src/disk", "src/stop", "src/sound", "src/scores", "src/stick", "src/lexicon",
	"../src/rules", "../src/controls", "../src/music", "gen/tables", "gen/text", "gen/songs"];
LibModules = ["dos", "psg", "ayfx/ayfx_player"];
Machine = "1";
Target = "DOS1";
DOSParseArg = false;
CompileSkipOld = false;
Optim = "Size";
// Leave CompileComplexity alone: from 10000 allocations up, SDCC 4.6 used a stale
// register in a loop of video.c.

// The game is built as an MSX-DOS program, but the disk has no MSX-DOS:
// tools/pack_msx1.py makes the disk, and boot/loader.asm starts the game.
DskTool = "none";
