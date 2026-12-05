# Deterministic gameplay checks run in the real 8086 emulator with /TEST.
tests_extended:
    call init_game
    # A full-length bow cannot enter a reef even though its center is water.
    mov word ptr [water_rx],11
    mov word ptr [water_ry],11
    mov word ptr [check_x],40
    mov word ptr [check_y],56
    call check_water
    cmp byte ptr [check_result],1
    jne test_fail
    # Diagonal shell course and arc ground-plane position are deterministic.
    mov ax,100
    mov bx,100
    mov dl,1
    call step_shell8
    cmp ax,102
    jne test_fail
    cmp bx,98
    jne test_fail
    # Expired shells create water effects rather than silently disappearing.
    call init_game
    mov byte ptr [player_bullet],1
    mov word ptr [player_bx],136
    mov word ptr [player_by],120
    mov byte ptr [player_bdir],0
    mov byte ptr [player_brng],3
    call player_shot_tick
    cmp byte ptr [player_bullet],0
    jne test_fail
    cmp byte ptr [effects],14
    jne test_fail
    cmp word ptr [effects+4],117
    jne test_fail
    mov cx,14
test_effect_age:
    call effects_tick
    loop test_effect_age
    cmp byte ptr [effects],0
    jne test_fail
    # Surface destroyers take two hits; the second hit awards exactly one kill.
    call init_game
    mov si,offset ship_enemies
    mov byte ptr [si],1
    mov byte ptr [si+12],2
    mov word ptr [si+2],136
    mov word ptr [si+4],100
    mov byte ptr [player_bullet],1
    mov word ptr [player_bx],136
    mov word ptr [player_by],110
    mov byte ptr [player_bdir],0
    mov byte ptr [player_brng],48
    call player_shot_tick
    cmp byte ptr [ship_enemies],1
    jne test_fail
    cmp byte ptr [ship_enemies+12],1
    jne test_fail
    cmp byte ptr [score],0
    jne test_fail
    mov byte ptr [player_bullet],1
    mov word ptr [player_bx],136
    mov word ptr [player_by],110
    mov byte ptr [player_brng],48
    call player_shot_tick
    cmp byte ptr [ship_enemies],0
    jne test_fail
    cmp byte ptr [score],1
    jne test_fail
    # A torpedo advances 2px while a shell advances 3px on the same tick.
    call init_game
    mov di,offset ship_shots
    mov byte ptr [di],1
    mov byte ptr [di+1],1
    mov word ptr [di+2],180
    mov word ptr [di+4],100
    mov byte ptr [di+6],2
    mov byte ptr [di+7],84
    call enemy_shots_tick
    cmp word ptr [ship_shots+4],102
    jne test_fail
    cmp byte ptr [ship_shots+7],82
    jne test_fail
    # Sound toggle is edge-triggered: holding M does not repeatedly flip it.
    mov byte ptr [sound_on],0
    mov byte ptr [key_state+0x32],1
    call handle_controls
    cmp byte ptr [sound_on],1
    jne test_fail
    call handle_controls
    cmp byte ptr [sound_on],1
    jne test_fail
    mov byte ptr [key_state+0x32],0
    call handle_controls
    mov byte ptr [key_state+0x32],1
    call handle_controls
    cmp byte ptr [sound_on],0
    jne test_fail
    mov byte ptr [key_state+0x32],0
    # Exercise an entire 12-enemy wave through the real shell damage/score code.
    call init_game
    mov bp,12
test_wave_ship:
    mov byte ptr [next_spawn],1
    call enemy_spawn_tick
    mov word ptr [ship_enemies+2],136
    mov word ptr [ship_enemies+4],100
    mov byte ptr [player_bullet],1
    mov word ptr [player_bx],136
    mov word ptr [player_by],110
    mov byte ptr [player_bdir],0
    mov byte ptr [player_brng],48
    call player_shot_tick
    cmp byte ptr [ship_enemies],0
    je test_wave_sunk
    mov byte ptr [player_bullet],1
    mov word ptr [player_bx],136
    mov word ptr [player_by],110
    mov byte ptr [player_brng],48
    call player_shot_tick
test_wave_sunk:
    cmp byte ptr [ship_enemies],0
    jne test_fail
    dec bp
    jnz test_wave_ship
    cmp byte ptr [score],12
    jne test_fail
    cmp byte ptr [wave_total],12
    jne test_fail
    cmp byte ptr [screen_state],2
    jne test_fail
    mov byte ptr [next_spawn],1
    call enemy_spawn_tick
    cmp byte ptr [ship_enemies],0
    jne test_fail
    ret
