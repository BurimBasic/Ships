scene_arch: .asciz "ARCH.BIN"
scene_ranks: .asciz "RANKS.BIN"
scene_deck: .asciz "TAKEOFF.BIN"
scene_carrier: .asciz "CARRIER.BIN"
scene_carrier_direct: .asciz "CARDIR.BIN"
scene_airbomb: .asciz "AIRBOMB.BIN"
scene_airlog: .asciz "AIRLOG.BIN"
scene_bismarck: .asciz "BISMARCK.BIN"
scene_salvo: .asciz "BISSALVO.BIN"
scene_direct: .asciz "BISDRCT.BIN"
scene_reverse: .asciz "BISREV.BIN"
scene_reverse_direct: .asciz "REVDRCT.BIN"
scene_rkt0: .asciz "RKT0.BIN"
scene_rkt1: .asciz "RKT1.BIN"
scene_rkt2: .asciz "RKT2.BIN"
scene_rkt3: .asciz "RKT3.BIN"
scene_hit: .asciz "RKTHIT.BIN"
scene_sink1: .asciz "SINK1.BIN"
scene_sink2: .asciz "SINK2.BIN"
scene_dirty: .asciz "DIRTY.BIN"
scene_full: .asciz "FULL.BIN"
visual_scenes:
    mov byte ptr [level],1
    call level_init
    mov ax,336
    mov bx,224
    call scene_player
    mov word ptr [camera_x],128
    mov word ptr [camera_y],64
    call scene_draw
    mov dx,offset scene_arch
    call capture_screen
    mov byte ptr [level],7
    call level_init
    mov ax,400
    mov bx,272
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],96
    mov si,offset enemies
    mov ax,304
    mov bx,144
    mov dl,4
    call scene_ship
    add si,EN_SIZE
    mov ax,352
    mov dl,3
    call scene_ship
    add si,EN_SIZE
    mov ax,408
    mov bx,152
    mov dl,2
    call scene_ship
    mov byte ptr [si+7],1
    mov byte ptr [si+23],1
    add si,EN_SIZE
    mov ax,464
    mov bx,160
    mov dl,1
    call scene_ship
    mov byte ptr [si+7],1
    mov byte ptr [si+23],1
    call scene_draw
    mov dx,offset scene_ranks
    call capture_screen
    mov byte ptr [level],5
    call level_init
    mov ax,400
    mov bx,168
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],0
    mov si,offset enemies+EN_SIZE
    mov ax,336
    mov bx,112
    mov dl,4
    call scene_ship
    add si,EN_SIZE
    mov ax,464
    mov dl,3
    call scene_ship
    mov word ptr [air_wave],0
    mov bp,6
    call scene_advance
    mov dx,offset scene_deck
    call capture_screen
    mov bp,28
    call scene_advance
    mov dx,offset scene_carrier
    call capture_screen
    mov dx,offset scene_carrier_direct
    call scene_direct_boss
    mov bp,14
    call scene_advance
    mov dx,offset scene_airbomb
    call capture_screen
    mov dx,offset scene_airlog
    mov si,offset shots
    mov cx,SHOT_COUNT*SHOT_SIZE+BONUS_COUNT*BONUS_SIZE+PLANE_COUNT*PLANE_SIZE
    call write_blob
    mov byte ptr [level],10
    call level_init
    mov ax,432
    mov bx,176
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],0
    mov si,offset enemies+EN_SIZE
    mov ax,320
    mov bx,128
    mov dl,3
    call scene_ship
    add si,EN_SIZE
    mov ax,480
    mov dl,4
    call scene_ship
    call scene_draw
    mov dx,offset scene_bismarck
    call capture_screen
    mov dx,offset scene_direct
    call scene_direct_boss
    mov si,[boss_ptr]
    call enemy_fire
    mov bp,20
    call scene_advance
    mov dx,offset scene_salvo
    call capture_screen
    mov si,[boss_ptr]
    mov word ptr [si+2],592
    mov byte ptr [si+6],3
    call scene_draw
    mov dx,offset scene_reverse
    call capture_screen
    mov dx,offset scene_reverse_direct
    call scene_direct_boss
    mov byte ptr [level],3
    call level_init
    mov ax,400
    mov bx,300
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],160
    mov si,offset enemies
    mov ax,464
    mov bx,240
    mov dl,1
    call scene_ship
    mov byte ptr [rocket_charge],1
    mov byte ptr [shift_latch],0
    mov byte ptr [key_state+0x2a],1
    call weapons_tick
    mov byte ptr [key_state+0x2a],0
    call scene_draw
    mov dx,offset scene_rkt0
    call capture_screen
    mov bp,6
    call scene_rocket_advance
    mov dx,offset scene_rkt1
    call capture_screen
    mov bp,10
    call scene_rocket_advance
    mov dx,offset scene_rkt2
    call capture_screen
    mov bp,8
    call scene_rocket_advance
    mov dx,offset scene_rkt3
    call capture_screen
    mov bp,180
scene_rocket_wait:
    push bp
    call effects_tick
    call rocket_tick
    inc word ptr [tick_count]
    call scene_draw
    pop bp
    cmp byte ptr [rocket_on],0
    je scene_rocket_hit
    dec bp
    jnz scene_rocket_wait
scene_rocket_hit:
    mov dx,offset scene_hit
    call capture_screen
    mov bp,12
    call scene_rocket_advance
    mov dx,offset scene_sink1
    call capture_screen
    mov bp,18
    call scene_rocket_advance
    mov dx,offset scene_sink2
    call capture_screen
    # Include a clipped large hull, then clear everything and compare dirty/full rendering.
    mov si,offset enemies+EN_SIZE
    mov ax,274
    mov bx,256
    mov dl,0
    call scene_ship
    mov byte ptr [si+6],1
    call scene_draw
    push ds
    pop es
    mov di,offset enemies
    mov cx,EN_COUNT*EN_SIZE+SHOT_COUNT*SHOT_SIZE+BONUS_COUNT*BONUS_SIZE+PLANE_COUNT*PLANE_SIZE+FX_COUNT*FX_SIZE
    xor al,al
    rep stosb
    call scene_draw
    mov dx,offset scene_dirty
    call capture_screen
    mov byte ptr [scene_valid],0
    call scene_draw
    mov dx,offset scene_full
    call capture_screen
    call helm_visual_scenes
    call cover_scenes
    call tactical_scenes
    ret
scene_direct_boss:
    push dx
    call boss_cache_restore
    mov byte ptr [boss_world_active],0
    mov ax,[boss_ptr]
    mov [saved_ship],ax
    mov word ptr [boss_ptr],0
    mov byte ptr [scene_valid],0
    call scene_draw
    pop dx
    call capture_screen
    mov ax,[saved_ship]
    mov [boss_ptr],ax
    ret
scene_ship:
    mov byte ptr [si],1
    mov [si+1],dl
    mov [si+2],ax
    mov [si+4],bx
    mov byte ptr [si+6],0
    push ax
    push bx
    xor bx,bx
    mov bl,dl
    mov al,[rank_hp+bx]
    mov [si+7],al
    mov [si+22],al
    pop bx
    pop ax
    ret
scene_player:
    mov [player_x],ax
    mov [player_y],bx
    mov cl,3
    shl ax,cl
    shl bx,cl
    mov [player_fx],ax
    mov [player_fy],bx
    mov byte ptr [player_invul],255
    ret
scene_draw:
    mov ax,[radio_ptr]
    or ax,[radio_hold]
    jz scene_radio_clear
    mov word ptr [radio_ptr],0
    mov word ptr [radio_hold],0
    mov byte ptr [scene_valid],0
scene_radio_clear:
    call render_frame
    call hud_static
    call hud_update
    ret
scene_advance:
    push bp
    call game_tick
    inc word ptr [tick_count]
    call scene_draw
    pop bp
    dec bp
    jnz scene_advance
    ret
scene_rocket_advance:
    push bp
    call effects_tick
    call rocket_tick
    inc word ptr [tick_count]
    call scene_draw
    pop bp
    dec bp
    jnz scene_rocket_advance
    ret
