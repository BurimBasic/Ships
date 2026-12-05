.equ WORLD_W,768
.equ WORLD_H,512
.equ MAP_W,48
.equ MAP_H,32
.equ EN_COUNT,6
.equ EN_SIZE,24
.equ SHOT_COUNT,16
.equ SHOT_SIZE,20
.equ BONUS_COUNT,4
.equ BONUS_SIZE,8
.equ PLANE_COUNT,4
.equ PLANE_SIZE,12
.equ FX_COUNT,16
.equ FX_SIZE,8
.equ SFX_GUN,0
.equ SFX_HEAVY,1
.equ SFX_SPLASH,2
.equ SFX_HIT,3
.equ SFX_ROCK,4
.equ SFX_BLAST,5
.equ SFX_ROCKET,6
.equ SFX_MINE,7
.equ SFX_PICKUP,8
banner: .ascii "SHIPS v0.14  ROCK SHIELD\r\n$"
test_pass: .ascii "SHIPS /TEST PASS\r\n$"
test_bad: .ascii "SHIPS /TEST FAIL\r\n$"
key_state: .space 128
old_int09_off: .word 0
old_int09_seg: .word 0
last_tick: .word 0
tick_count: .word 0
rng: .word 0x7169
frame_seg: .word 0xb800
cache_seg: .word 0
boss_buffer_seg: .word 0
boss_cached_ptr: .word 0
sprite_data_seg: .word 0
art_cache_seg: .word 0
scene_valid: .byte 0
last_camera_x: .word 0
last_camera_y: .word 0
old_left: .space 192
old_right: .space 192
new_left: .space 192
new_right: .space 192
test_mode: .byte 0
capture_mode: .byte 0
paused: .byte 0
screen_state: .byte 0
pause_latch: .byte 0
pause_drawn: .byte 0
restart_latch: .byte 0
space_latch: .byte 0
sound_latch: .byte 0
shift_latch: .byte 0
tab_latch: .byte 0
level_latch: .byte 0
autopilot: .byte 0
auto_end_wait: .word 0
auto_replan: .byte 0
auto_fire: .byte 0
auto_input_x: .word 0
auto_input_y: .word 0
auto_way_x: .word 400
auto_way_y: .word 400
auto_target: .word 0
.equ auto_parent,0xe100
.equ auto_queue,0xe280
auto_start: .word 0
auto_goal: .word 0
auto_head: .word 0
auto_tail: .word 0
auto_flow: .word 0
auto_node: .word 0
auto_dx: .word 0,1,0,-1
auto_dy: .word -24,0,24,0
turret_dir: .byte 0
turret_goal: .byte 0
turret_target: .word 0
turret_range: .word 0xffff
turret_lead_x: .word 0
turret_lead_y: .word 0
turret_mount_x: .word 0
turret_mount_y: .word 0
view_player_x: .word 400
view_player_y: .word 440
prev_player_x: .word 400
prev_player_y: .word 440
render_half: .byte 1
frame_timer_ready: .byte 0
frame_clock: .word 0
last_frame: .word 0
frame_phase: .word 0
clock_bios_phase: .byte 0
sound_on: .byte 1
speaker_ticks: .byte 0
sound_kind: .byte 0
sound_pitch: .word 1600
level: .byte 1
score: .byte 0
lives: .byte 3
harbor_hp: .byte 8
wave_total: .byte 0
wave_goal: .byte 6
spawn_wait: .word 72
spawn_lane: .byte 0
active_limit: .byte 2
map_variant: .byte 0
tactic: .byte 0
tactic_timer: .word 600
tactic_roles:
 .byte 2,1,0,1,3,1
 .byte 2,0,2,1,2,0
 .byte 3,2,3,1,0,3
 .byte 0,3,0,2,3,0
contact_x: .word 400
contact_y: .word 440
contact_timer: .word 0
.equ map_tiles,0xe580
player_fx: .word 3200
player_fy: .word 3520
player_x: .word 400
player_y: .word 440
player_vx: .word 0
player_vy: .word 0
player_dir: .byte 0
player_goal: .byte 0
player_turn: .byte 0
player_turn_blocked: .byte 0
player_invul: .byte 0
pilot_input: .byte 0
helm_sign: .byte 1
input_x: .word 0
input_y: .word 0
drive_x: .word 0,20,28,20,0,-20,-28,-20
drive_y: .word -28,-20,0,20,28,20,0,-20
step_x: .word 0,2,3,2,0,-2,-3,-2
step_y: .word -3,-2,0,2,3,2,0,-2
player_rx: .word 4,8,11,8,4,8,11,8
player_ry: .word 11,8,4,8,11,8,4,8
camera_x: .word 272
camera_y: .word 320
camera_goal_x: .word 272
camera_goal_y: .word 320
shell_reload: .byte 0
rocket_charge: .byte 0
rocket_on: .byte 0
rocket_age: .word 0
rocket_x: .word 0
rocket_y: .word 0
rocket_dir: .byte 0
rocket_height: .byte 0
rocket_target: .word 0
mine_on: .byte 0
mine_x: .word 0
mine_y: .word 0
mine_arm: .byte 0
enemies: .space EN_COUNT*EN_SIZE
shots: .space SHOT_COUNT*SHOT_SIZE
bonuses: .space BONUS_COUNT*BONUS_SIZE
planes: .space PLANE_COUNT*PLANE_SIZE
effects: .space FX_COUNT*FX_SIZE
fx_cursor: .word 0
boss_ptr: .word 0
boss_max: .byte 0
boss_hp: .byte 0
boss_phase: .byte 0
air_wave: .word 0
drop_counter: .byte 0
# rank: Bismarck, flagship, heavy cruiser, cruiser, destroyer, carrier.
rank_hp: .byte 36,5,4,3,2,10
rank_length: .word 256,44,36,28,22,128
rank_beam: .byte 60,18,14,12,10,44
rank_period: .byte 10,4,3,2,1,6
rank_turn: .byte 18,13,10,7,4,20
rank_fire_adjust: .byte 0,42,28,14,0,0
level_goals: .byte 6,8,10,12,13,16,18,20,22,25
level_limits: .byte 2,3,3,4,5,5,5,6,6,6
level_fire: .byte 150,140,130,120,110,100,92,84,76,68
wave_ranks:
 .byte 4,4,4,4,4,4,4,4
 .byte 4,4,3,4,4,3,4,4
 .byte 4,3,4,2,4,3,4,3
 .byte 4,3,2,4,1,3,4,2
 .byte 4,3,4,2,4,3,1,4
 .byte 3,4,2,3,1,4,2,3
 .byte 3,2,4,1,3,2,4,1
 .byte 2,3,1,4,2,1,3,2
 .byte 2,1,3,2,1,4,2,1
 .byte 1,2,3,1,2,4,1,2
spawn_points: .word 112,400,656,80,720,368
spawn_flows: .byte 1,0,2,1,2,3
station_x: .word 400,112,656,400
station_y: .word 400,400,400,240
check_x: .word 0
check_y: .word 0
water_rx: .word 4
water_ry: .word 11
check_result: .byte 0
check_col: .word 0
check_last_col: .word 0
check_row: .word 0
check_last_row: .word 0
target_x: .word 0
target_y: .word 0
delta_x: .word 0
delta_y: .word 0
aim_dir: .byte 0
impact_x: .word 0
impact_y: .word 0
damage_amount: .byte 1
shot_type: .byte 0
shot_owner: .byte 0
shot_life: .word 64
best_distance: .word 0xffff,0xffff
rocket_step_x: .word 0,4,5,4,0,-4,-5,-4
rocket_step_y: .word -5,-4,0,4,5,4,0,-4
plane_step_x: .word 0,3,4,3,0,-3,-4,-3
plane_step_y: .word -4,-3,0,3,4,3,0,-3
tmpx: .word 0
tmpy: .word 0
temp: .word 0
saved_ship: .word 0
scratch: .space 32
sprite_x: .word 0
sprite_y: .word 0
sprite_ptr: .word 0
sprite_color: .byte 3
sprite_row: .byte 0
sprite_col: .byte 0
sprite_mask: .byte 0
sprite_w: .word 24
sprite_h: .word 24
sprite_left: .word 0
sprite_top: .word 0
blit_shift: .byte 0
blit_col: .word 0
blit_row: .word 0
blit_bytes: .word 0
map_row: .word 0
map_col: .word 0
map_local_row: .word 0
map_local_col: .word 0
map_screen_row: .word 0
fx_kind: .byte 0
fx_life: .byte 0
fx_rank: .byte 4
fx_heading: .byte 0
sprite_fade: .byte 0
blit_fade_mask: .byte 255
blit_carry_mask: .byte 0
blit_carry_data: .byte 0
hud_tick: .byte 0
msg_loss: .asciz "GAME OVER"
msg_harbor: .asciz "HARBOR LOST"
msg_win: .asciz "SECTOR CLEAR - SPACE"
msg_complete: .asciz "CAMPAIGN COMPLETE"
msg_pause: .asciz "PAUSED"
hud_title: .asciz "SHIPS"
hud_level: .asciz "LEVEL"
hud_sunk: .asciz "SUNK"
hud_lives: .asciz "LIVES"
hud_engine: .asciz "ENGINE"
hud_rocket: .asciz "ROCKET"
hud_base: .asciz "BASE"
hud_boss: .asciz "BOSS"
hud_help: .asciz "P/R/M"
hud_tab: .asciz "TAB:AI"
hud_levels: .asciz "F1-10"
hud_auto: .asciz "AUTO  "
hud_manual: .asciz "MANUAL"
hud_empty: .asciz "       "
hud_tactics:
 .asciz "SCREEN"
 .asciz "SCOUT"
 .asciz "FLANK"
 .asciz "ASSAULT"
hud_tactic_ptrs: .word hud_tactics,hud_tactics+7,hud_tactics+13,hud_tactics+19
gfx_plume: .byte 0x18,0x18,0x5a,0x3c,0x3c,0x7e,0x24,0
gfx_spray: .byte 0x42,0,0x24,0x18,0,0x81,0x24,0
gfx_ring: .byte 0x18,0x66,0x81,0x81,0x81,0x81,0x66,0x18
gfx_flash: .byte 0x24,0x99,0x5a,0x7e,0x7e,0x5a,0x99,0x24
gfx_smoke: .byte 0x18,0x3c,0x7e,0x7e,0x3c,0x7e,0x3c,0x18
gfx_fire0: .byte 0x08,0x0c,0x24,0x36,0x7e,0x7e,0x3c,0x18
gfx_fire1: .byte 0x20,0x30,0x24,0x6c,0x7e,0x7e,0x3c,0x18
gfx_mine: .byte 0,0x24,0x18,0x5a,0x5a,0x18,0x24,0
gfx_life: .byte 0x7e,0x42,0x5a,0x7e,0x5a,0x42,0x7e,0
gfx_bonus_rocket: .byte 0x7e,0x42,0x4a,0x5e,0x4a,0x42,0x7e,0
gfx_plane: .byte 0x18,0x18,0x18,0xff,0x7e,0x18,0x3c,0x24
gfx_rocket: .byte 0x18,0x18,0x3c,0x3c,0x7e,0x18,0x24,0x18
gfx_shell: .byte 0,0,0x18,0x18,0x18,0,0,0
gfx_torpedo: .byte 0x18,0x18,0x18,0x18,0,0x24,0,0x42
gfx_mortar: .byte 0,0x18,0x3c,0x3c,0x3c,0x18,0,0
gfx_heavy_shell: .byte 0,0x18,0x3c,0x3c,0x3c,0x3c,0x18,0
