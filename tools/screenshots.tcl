# Plays LETRASOL in openMSX and takes the pictures for the documentation.
# Run by tools/screenshots.py, which passes:
#   LETRASOL_SHOTS      the folder for the raw screenshots
#   LETRASOL_ANSWER_BP  the address of Lexicon_GetAnswer, from out/letrasol.map
#
# Times are emulated seconds from power-on. The emulator runs flat out between
# pictures and at normal speed while it takes them, so they are not stale.
set throttle off
set ::out $::env(LETRASOL_SHOTS)
set ::recording 0

# Key matrix positions: row and bit (MSXgl's bios_var.h, M_NEWKEY).
array set ::K {
	1 {0 0x02} 2 {0 0x04} 3 {0 0x08}
	A {2 0x40} B {2 0x80} C {3 0x01} D {3 0x02} E {3 0x04} F {3 0x08} G {3 0x10}
	H {3 0x20} I {3 0x40} J {3 0x80} K {4 0x01} L {4 0x02} M {4 0x04} N {4 0x08}
	O {4 0x10} P {4 0x20} Q {4 0x40} R {4 0x80} S {5 0x01} T {5 0x02} U {5 0x04}
	V {5 0x08} W {5 0x10} X {5 0x20} Y {5 0x40} Z {5 0x80}
	F2 {6 0x40} ESC {7 0x04} BS {7 0x20} RET {7 0x80}
}

# The steps run at fixed times, scheduled when the script loads. A step that
# needs the answer schedules its keys when it runs, so its times are relative.
proc press {at key} {
	lassign $::K($key) row bit
	after time $at "keymatrixdown $row $bit"
	after time [expr {$at + 0.06}] "keymatrixup $row $bit"
}
proc guess {at word} {
	foreach key [concat [split $word {}] RET] {
		press $at $key
		set at [expr {$at + 0.15}]
	}
}
proc normal {at} { after time $at { incr ::recording; set throttle on } }
proc fast {at} {
	after time $at { if {[incr ::recording -1] == 0} { set throttle off } }
}
proc shot {at name} {
	normal [expr {$at - 0.3}]
	after time $at "screenshot -raw [file join $::out $name.png]"
	fast [expr {$at + 0.01}]
}
proc frames {from to fps name} {
	normal [expr {$from - 0.3}]
	set n 0
	for {set at $from} {$at < $to} {set at [expr {$from + $n / double($fps)}]} {
		after time $at "screenshot -raw [format %s/%s-%03d.png $::out $name $n]"
		incr n
	}
	fast $to
}

# Lexicon_GetAnswer(lexicon, index, letters): letters is on the stack.
# Letters are numbered A=0 ... N=13, Ñ=14, O=15 ... Z=26.
set ::letters 0
debug set_bp $::env(LETRASOL_ANSWER_BP) {} {
	set ::letters [peek16 [expr {[reg sp] + 2}]]
}
proc answer {} {
	set word {}
	for {set i 0} {$i < 5} {incr i} {
		set c [peek [expr {$::letters + $i}]]
		if {$c > 14} { incr c -1 }
		append word [format %c [expr {65 + $c}]]
	}
	return $word
}

# The title: its logo animation, then the About page.
frames 16 23.1 10 title
shot 24 title
press 24.5 F2
shot 26 about
press 26.5 RET

# A round in English, won on the fourth guess.
press 29 1
frames 31 46 8 round
guess 31.5 CRANE
guess 34.5 SLOTH
guess 37.5 PIVOT
shot 40 game
after time 40.5 { guess 0.1 [answer] }
shot 45 win
press 46.5 RET
press 48 ESC

# A round in Portuguese, lost: night falls.
press 51 2
set at 53
foreach word {TERRA CAMPO NUVEM PEDRA MUNDO VERDE} {
	guess $at $word
	set at [expr {$at + 2.5}]
}
shot 71 lose
press 72 ESC

# Spanish, with its Ñ key on the screen keyboard.
press 75 3
guess 77 PLAYA
guess 79.5 MONTE
shot 82 game-es

after time 83 { exit }
