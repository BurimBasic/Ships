# Preserve one missile created by the real Bismarck salvo, aimed into the crag.
prepare_cover_missile:
    mov byte ptr [level],10
    call level_init
    mov ax,192
    mov bx,240
    call scene_player
    mov word ptr [camera_x],80
    mov word ptr [camera_y],96
    mov si,[boss_ptr]
    call enemy_fire
    mov si,offset shots
    mov cx,SHOT_COUNT
prepare_missile_clear:
    cmp si,offset shots+6*SHOT_SIZE
    je prepare_missile_keep
    mov byte ptr [si],0
prepare_missile_keep:
    add si,SHOT_SIZE
    loop prepare_missile_clear
    mov di,offset shots+6*SHOT_SIZE
    mov word ptr [di+2],192*8
    mov word ptr [di+4],124*8
    mov word ptr [di+6],0
    mov word ptr [di+8],24
    mov byte ptr [di+12],4
    mov word ptr [tick_count],1
    mov bp,4
prepare_missile_fx:
    call effects_tick
    dec bp
    jnz prepare_missile_fx
    ret
tests_rocket_cover:
    mov byte ptr [test_stage],32
    call prepare_cover_missile
    cmp byte ptr [shots+6*SHOT_SIZE+1],4
    jne test_fail
    call shots_tick
    cmp byte ptr [shots+6*SHOT_SIZE],1
    jne test_fail
    call shots_tick
    cmp byte ptr [shots+6*SHOT_SIZE],0
    jne test_fail
    cmp byte ptr [effects+1],7
    jne test_fail
    cmp byte ptr [lives],3
    jne test_fail
    mov byte ptr [test_stage],33
    call prepare_cover_missile
    mov word ptr [shots+6*SHOT_SIZE+2],144*8
    mov bp,12
test_missile_shore:
    call shots_tick
    dec bp
    jnz test_missile_shore
    cmp byte ptr [shots+6*SHOT_SIZE],1
    jne test_fail
    mov byte ptr [test_stage],34
    call prepare_cover_missile
    mov word ptr [shots+6*SHOT_SIZE+4],228*8
    mov byte ptr [player_invul],0
    call shots_tick
    cmp byte ptr [shots+6*SHOT_SIZE],0
    jne test_fail
    cmp byte ptr [lives],2
    jne test_fail
    mov byte ptr [test_stage],35
    mov byte ptr [sound_on],1
    mov al,SFX_GUN
    call sound_event
    mov bx,[sfx_ptr]
    call sound_event
    cmp bx,[sfx_ptr]
    jne test_fail
    mov al,SFX_BLAST
    call sound_event
    cmp byte ptr [sfx_priority],3
    jne test_fail
    mov al,SFX_GUN
    call sound_event
    cmp byte ptr [sfx_priority],3
    jne test_fail
    mov byte ptr [sound_on],0
    call sound_tick
    cmp byte ptr [speaker_ticks],0
    jne test_fail
    mov byte ptr [sound_on],1
    mov byte ptr [voice_active],1
    mov al,SFX_GUN
    call sound_event
    cmp byte ptr [speaker_ticks],0
    jne test_fail
    mov byte ptr [voice_active],0
    mov byte ptr [sound_on],0
    ret
missile_before: .asciz "RMIS0.BIN"
missile_coast: .asciz "RMIS1.BIN"
missile_rock: .asciz "RMISHIT.BIN"
missile_log: .asciz "RLOG.BIN"
missile_observations: .space 63
rocket_cover_scenes:
    call prepare_cover_missile
    mov di,offset missile_observations
    call record_cover_missile
    call scene_draw
    mov dx,offset missile_before
    call capture_screen
    call shots_tick
    mov di,offset missile_observations+21
    call record_cover_missile
    call scene_draw
    mov dx,offset missile_coast
    call capture_screen
    call shots_tick
    mov di,offset missile_observations+42
    call record_cover_missile
    call scene_draw
    mov dx,offset missile_rock
    call capture_screen
    mov dx,offset missile_log
    mov si,offset missile_observations
    mov cx,63
    call write_blob
    ret
record_cover_missile:
    push ds
    pop es
    mov si,offset shots+6*SHOT_SIZE
    mov cx,SHOT_SIZE
    rep movsb
    mov al,[lives]
    stosb
    ret
