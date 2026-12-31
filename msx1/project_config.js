// LETRASOL for MSX1. Built by the Makefile in this folder.
ProjName = "letrasol";
ProjModules = ["src/main", "src/stop", "src/disk", "src/video"];
LibModules = ["system", "bios", "vdp", "memory", "dos"];
Machine = "1";
Target = "DOS1";
DOSParseArg = false;
CompileSkipOld = false;
Optim = "Speed";

// Everything in gen/ goes on the disk. tools/check_msx1.py checks that it did.
DiskFiles = require("fs").readdirSync("gen").sort().map(name => `gen/${name}`);

// The folder emul/dos1 is the disk. MSXgl's tool for disk images does not run on
// a Mac, and its failure would hide a real one.
DskTool = "none";
