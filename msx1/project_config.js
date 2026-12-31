// LETRASOL for MSX1. Built by the Makefile in this folder.
ProjName = "letrasol";
ProjModules = ["src/main", "src/screens", "src/board", "src/video", "src/disk", "src/stop", "src/sound", "src/lexicon",
	"../src/rules", "../src/controls", "gen/tables", "gen/text"];
LibModules = ["system", "bios", "vdp", "memory", "dos"];
Machine = "1";
Target = "DOS1";
DOSParseArg = false;
CompileSkipOld = false;
Optim = "Speed";

// Everything in gen/disk/ goes on the disk. tools/check_msx1.py checks that it did.
DiskFiles = require("fs").readdirSync("gen/disk").sort().map(name => `gen/disk/${name}`);

// The folder emul/dos1 is the disk. MSXgl's tool for disk images does not run on
// a Mac, and its failure would hide a real one.
DskTool = "none";
