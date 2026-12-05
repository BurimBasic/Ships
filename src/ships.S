.intel_syntax noprefix
.code16
.arch i8086
.section .text
.global _start
_start:
    jmp start
.include "src/campaign-state.inc"
.include "src/campaign-main.inc"
.include "src/platform.inc"
.include "src/campaign-physics.inc"
.include "src/campaign-pilot.inc"
.include "src/campaign-clock.inc"
.include "src/campaign-render.inc"
.include "src/campaign-sprite-cache.inc"
.include "src/campaign-boss.inc"
.include "src/campaign-boss-cache.inc"
.include "src/campaign-ai.inc"
.include "src/campaign-combat.inc"
.include "src/campaign-air.inc"
.include "src/campaign-radio.inc"
.include "src/campaign-harbor.inc"
.include "src/campaign-audio.inc"
.include "src/campaign-sfx.inc"
.include "src/campaign-test.inc"
.include "src/cover-test.inc"
.include "src/tactical-test.inc"
.include "src/tactical-scenes.inc"
.include "src/rocket-cover-test.inc"
.include "src/sfx-test.inc"
.include "src/campaign-art.inc"
.include "src/campaign-maps.inc"
.include "src/voice-data.inc"
.global image_end
image_end:
