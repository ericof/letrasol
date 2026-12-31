// Effects test for the MSX1 version. Built by the Makefile in this folder.
ProjName = "msx1test";
ProjModules = ["src/main"];
LibModules = ["system", "bios", "vdp", "memory"];
Machine = "1";
Target = process.env.TARGET || "ROM_32K"; // or DOS1, for a disk
CompileSkipOld = false;
Optim = "Speed";
