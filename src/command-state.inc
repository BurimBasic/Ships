.equ SFX_GUN,0
.equ SFX_HEAVY,1
.equ SFX_SPLASH,2
.equ SFX_HIT,3
.equ SFX_ROCK,4
.equ SFX_BLAST,5
.equ SFX_ROCKET,6
.equ SFX_MINE,7
.equ SFX_PICKUP,8
.equ CE_SIZE,32
.equ CS_SIZE,22
.equ COMMAND_BB_Y,-48
cmd_banner: .ascii "BISMARCK COMMAND v0.6\r\n$"
cmd_pass: .ascii "BISMARCK /TEST PASS\r\n$"
cmd_fail: .ascii "BISMARCK /TEST FAIL\r\n$"
key_state: .space 128
key_pressed: .space 128
old09_off: .word 0
old09_seg: .word 0
old08_off: .word 0
old08_seg: .word 0
frame_clock: .word 0
clock_phase: .byte 0
last_tick: .word 0
tick_count: .word 0
frame_seg: .word 0
backdrop_seg: .word 0
draw_seg: .word 0
camera_x: .word 0
camera_y: .word 0
sound_on: .byte 1
speaker_ticks: .byte 0
sound_pitch: .word 1600
voice_active: .byte 0
morse_active: .byte 0
morse_cooldown: .word 0
cmd_test: .byte 0
cmd_stage: .byte 0
cmd_state: .byte 0
cmd_hull: .byte 36
cmd_sunk: .byte 0
cmd_spawned: .byte 0
cmd_spawn_wait: .word 18
cmd_level: .byte 1
cmd_goal: .byte 4
cmd_level_goals: .byte 4,5,6,7,8,9,10,12,14,16
cmd_level_maxhp: .byte 2,2,3,3,4,4,4,5,5,5
cmd_enemy_ranges: .word 1024,1296,1600,1936
cmd_enemy_reload: .word 216,198,180,162
cmd_morse_pos: .byte 0
# One brief CQ call (dash dot dash dot / dash dash dot dash), once per sector.
cmd_morse_envelope:
    .word 2200,2200,2200,2200,2200,2200,0,0,2200,2200,0,0
    .word 2200,2200,2200,2200,2200,2200,0,0,2200,2200,0,0,0,0,0,0
    .word 2200,2200,2200,2200,2200,2200,0,0,2200,2200,2200,2200,2200,2200,0,0
    .word 2200,2200,0,0,2200,2200,2200,2200,2200,2200,0,0
cmd_bb_x: .word 416
cmd_bb_dir: .byte 1
cmd_move_clock: .byte 0
cmd_wave_phase: .word 0
cmd_sel_x: .byte 6
cmd_sel_y: .byte 4
cmd_weapon: .byte 0
cmd_reload: .word 0,0,0
cmd_fire_counts: .word 0,0,0
cmd_reload_period: .word 36,72,126
cmd_range_sq: .word 1024,6400,2304
cmd_min_range_sq: .word 0,1600,256
cmd_too_close: .byte 0
cmd_damage: .byte 1,3,2
cmd_arrow_repeat: .byte 0
cmd_tab_latch: .byte 0
cmd_fire_latch: .byte 0
cmd_m_latch: .byte 0
cmd_r_latch: .byte 0
cmd_radar_phase: .byte 0
cmd_message: .byte 0
cmd_message_life: .word 0
cmd_launch_kind: .byte 0
cmd_launch_age: .byte 0
cmd_order_x: .word 416
cmd_order_y: .word 288
cmd_origin_x: .word 416
cmd_origin_y: .word COMMAND_BB_Y+28
cmd_lock: .byte 255
cmd_in_range: .byte 0
cmd_distance10: .word 0
cmd_reach_cache_x: .word 0x8000
cmd_reach_cache_weapon: .byte 255
cmd_reach_center_x: .word 0
cmd_blocked: .byte 0
cmd_block_x: .word 0
cmd_block_y: .word 0
cmd_shot_owner: .byte 0
cmd_shot_kind: .byte 0
cmd_shot_damage: .byte 1
cmd_shot_target: .byte 255
cmd_created: .word 0
cmd_trace_record: .byte 0
cmd_trace_kind: .byte 0
cmd_trace_from_x: .word 0
cmd_trace_from_y: .word 0
cmd_trace_to_x: .word 0
cmd_trace_to_y: .word 0
cmd_trace_x: .word 0
cmd_trace_y: .word 0
cmd_trace_dx: .word 0
cmd_trace_dy: .word 0
cmd_trace_steps: .word 0
cmd_trace_count: .word 0
cmd_trace_points: .space 192
cmd_trace_hit: .byte 0
cmd_trace_hit_x: .word 0
cmd_trace_hit_y: .word 0
cmd_enemies: .space 4*CE_SIZE
cmd_shots: .space 12*CS_SIZE
cmd_effects: .space 8*8
cmd_mini_x: .word 0
cmd_mini_y: .word 0
cmd_raw_boss: .space 3584
cmd_old_left: .space 200
cmd_old_right: .space 200
cmd_new_left: .space 200
cmd_new_right: .space 200
cmd_mark_old: .byte 0
cmd_full_frame: .byte 1
cmd_hud: .space 123
cmd_hud_cache: .space 123
cmd_hud_hp: .byte 255
cmd_hud_offset: .word 0
cmd_hud_y: .word 168
cmd_tmp: .space 24
mono_expand: .byte 0,3,12,15,48,51,60,63,192,195,204,207,240,243,252,255
cmd_dx: .word 0,1,0,-1
cmd_dy: .word -1,0,1,0
cmd_missile_dx: .word 0,4,5,4,0,-4,-5,-4
cmd_missile_dy: .word -5,-4,0,4,5,4,0,-4
cmd_title: .asciz "BISMARCK CMD 0.6"
cmd_hp_title: .asciz "HULL"
cmd_chart_title: .asciz "CHART"
cmd_radar_title: .asciz "RADAR"
cmd_help: .asciz "ARROWS AIM  TAB WEAPON  ENTER/SHIFT FIRE"
cmd_digit: .byte 'A',0
cmd_weapon_names: .ascii "GUNS   MORTAR MISSILE"
cmd_word_range: .asciz "RANGE"
cmd_word_ready: .asciz "READY"
cmd_word_load: .asciz "LOAD"
cmd_word_sunk: .asciz "SUNK"
cmd_word_in: .asciz "IN"
cmd_word_out: .asciz "OUT"
cmd_word_clear: .asciz "CLEAR LINE"
cmd_word_coast: .asciz "COAST BLOCKS"
cmd_word_rock: .asciz "ROCK BLOCKS"
cmd_word_nolock: .asciz "CELL GUIDANCE"
cmd_word_lock: .asciz "TARGET LOCK"
cmd_reset_help: .asciz "R:RESET"
cmd_sound_help: .asciz "M:SOUND"
cmd_exit_help: .asciz "ESC"
cmd_messages:
 .word cmd_msg0,cmd_msg1,cmd_msg2,cmd_msg3,cmd_msg4,cmd_msg5,cmd_msg6,cmd_msg7,cmd_msg8,cmd_msg9,cmd_msg10,cmd_msg11,cmd_msg12,cmd_msg13,cmd_msg14
cmd_msg0: .asciz "HQ: CLEAR SECTOR. WATCH RADAR CONTACTS."
cmd_msg1: .asciz "OUT OF RANGE - CHOOSE ANOTHER WEAPON."
cmd_msg2: .asciz "BATTERY RELOADING."
cmd_msg3: .asciz "TOO CLOSE - SELECT GUNS OR ANOTHER CELL."
cmd_msg4: .asciz "MAIN BATTERY - FIRE!"
cmd_msg5: .asciz "MORTARS AWAY."
cmd_msg6: .asciz "MISSILE AWAY."
cmd_msg7: .asciz "HIT CONFIRMED."
cmd_msg8: .asciz "RAIDER SUNK."
cmd_msg9: .asciz "INCOMING FIRE!"
cmd_msg10: .asciz "SECTOR CLEAR. ENTER: NEXT SECTOR."
cmd_msg11: .asciz "BISMARCK LOST. R TO RESTART."
cmd_msg12: .asciz "SHOT STOPPED BY ISLAND OR MOUNTAIN."
cmd_msg13: .asciz "MISSILE IMPACT AT ASSIGNED POSITION."
cmd_msg14: .asciz "HQ: SECTOR 01. ENGAGE RAIDERS. OUT."
