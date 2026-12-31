// LETRASOL for MSX1. Built by the Makefile in this folder.
ProjName = "letrasol";
ProjModules = ["src/main", "src/screens", "src/board", "src/video", "src/disk", "src/stop", "src/sound", "src/stick", "src/lexicon",
	"../src/rules", "../src/controls", "gen/tables", "gen/text"];
LibModules = ["system", "bios", "vdp", "memory", "dos"];
Machine = "1";
Target = "DOS1";
DOSParseArg = false;
CompileSkipOld = false;
Optim = "Speed";

// The game is built as an MSX-DOS program, but the disk has no MSX-DOS:
// tools/pack_msx1.py makes the disk, and boot/loader.asm starts the game.
DskTool = "none";
