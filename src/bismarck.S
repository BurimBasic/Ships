.intel_syntax noprefix
.code16
.arch i8086
.section .text
.global _start
_start: jmp command_start
.include "src/command-state.inc"
.include "src/command-main.inc"
.include "src/command-render.inc"
.include "src/command-combat.inc"
.include "src/command-test.inc"
.include "src/command-rules-test.inc"
.include "src/command-new-scenes.inc"
.include "src/campaign-sfx.inc"
.include "src/speaker-effects.inc"
.include "src/cga-rows.inc"
.include "src/command-data.inc"
.global image_end
image_end:
