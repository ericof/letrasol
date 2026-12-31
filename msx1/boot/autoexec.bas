10 KEY OFF:COLOR 15,1,1:CLS
20 IF PEEK(&HFC4B)<&HDA THEN PRINT "LETRASOL needs more free memory.":PRINT:PRINT "Hold CTRL while the computer starts:":PRINT "it leaves out the second disk drive.":END
30 CLEAR 200,&H87FF
40 BLOAD "LETRASOL.BIN",R
