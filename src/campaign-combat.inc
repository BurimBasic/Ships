effects_tick:
    push si
    push cx
    mov si,offset effects
    mov cx,FX_COUNT
effect_age:
    cmp byte ptr [si],0
    je effect_age_next
    dec byte ptr [si]
effect_age_next:
    add si,FX_SIZE
    loop effect_age
    cmp byte ptr [shell_reload],0
    je effect_age_done
    dec byte ptr [shell_reload]
effect_age_done:
    pop cx
    pop si
    ret
effect_add:
    push ax
    push bx
    push cx
    push di
    mov di,offset effects
    mov cx,FX_COUNT
effect_find:
    cmp byte ptr [di],0
    je effect_place
    add di,FX_SIZE
    loop effect_find
    cmp byte ptr [fx_kind],3
    je effect_add_done
    cmp byte ptr [fx_kind],2
    je effect_add_done
    mov di,[fx_cursor]
    add di,offset effects
    add word ptr [fx_cursor],FX_SIZE
    cmp word ptr [fx_cursor],FX_COUNT*FX_SIZE
    jb effect_place
    mov word ptr [fx_cursor],0
effect_place:
    mov [di+2],ax
    mov [di+4],bx
    mov al,[fx_kind]
    mov [di+1],al
    mov al,[fx_life]
    mov [di],al
    mov al,[fx_rank]
    mov [di+6],al
    mov al,[fx_heading]
    mov [di+7],al
effect_add_done:
    pop di
    pop cx
    pop bx
    pop ax
    ret
water_impact:
    mov ax,[impact_x]
    mov bx,[impact_y]
    mov byte ptr [fx_kind],0
    mov byte ptr [fx_life],16
    call effect_add
    push dx
    mov dl,SFX_SPLASH
    call sound_at
    pop dx
    ret
blast_impact:
    mov ax,[impact_x]
    mov bx,[impact_y]
    mov byte ptr [fx_kind],1
    push ax
    call tile_at
    cmp al,25
    pop ax
    jb blast_effect_ready
    mov byte ptr [fx_kind],7
blast_effect_ready:
    mov byte ptr [fx_life],20
    call effect_add
    push dx
    mov dl,SFX_HIT
    cmp byte ptr [fx_kind],7
    jne blast_sound_ready
    mov dl,SFX_ROCK
blast_sound_ready:
    call sound_at
    pop dx
    ret
draw_effects:
    mov si,offset effects
    mov cx,FX_COUNT
draw_effect_loop:
    cmp byte ptr [si],0
    je draw_effect_next
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    mov [sprite_y],ax
    mov byte ptr [sprite_color],3
    cmp byte ptr [si+1],6
    je effect_sinking
    cmp byte ptr [si+1],7
    je effect_rock
    cmp byte ptr [si+1],3
    je effect_wake
    cmp byte ptr [si+1],2
    je effect_smoke
    cmp byte ptr [si+1],4
    je effect_flash
    cmp byte ptr [si+1],1
    je effect_explosion
    cmp byte ptr [si],11
    ja effect_plume
    cmp byte ptr [si],6
    ja effect_spray
    mov word ptr [sprite_ptr],offset gfx_ring
    mov byte ptr [sprite_color],1
    call draw_sprite_world
    sub word ptr [sprite_x],4
    call draw_sprite_world
    add word ptr [sprite_x],8
    call draw_sprite_world
    jmp draw_effect_next
effect_wake:
    mov word ptr [sprite_ptr],offset gfx_spray
    mov byte ptr [sprite_color],1
    jmp effect_draw
effect_smoke:
    mov word ptr [sprite_ptr],offset gfx_smoke
    mov byte ptr [sprite_color],1
    jmp effect_draw
effect_explosion:
    cmp byte ptr [si],10
    jbe effect_smoke
effect_flash:
    mov word ptr [sprite_ptr],offset gfx_flash
    jmp effect_draw
effect_plume:
    mov word ptr [sprite_ptr],offset gfx_plume
    sub word ptr [sprite_y],5
    jmp effect_draw
effect_spray:
    mov word ptr [sprite_ptr],offset gfx_spray
effect_draw:
    call draw_sprite_world
    jmp draw_effect_next
effect_rock:
    mov word ptr [sprite_ptr],offset gfx_flash
    mov byte ptr [sprite_color],2
    cmp byte ptr [si],10
    ja effect_draw
    mov word ptr [sprite_ptr],offset gfx_smoke
    mov byte ptr [sprite_color],3
    sub word ptr [sprite_y],6
    jmp effect_draw
effect_sinking:
    push si
    push cx
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    mov [sprite_y],ax
    mov al,48
    sub al,[si]
    xor ah,ah
    shr ax,1
    shr ax,1
    shr ax,1
    add [sprite_y],ax
    mov dl,[si]
    xor bx,bx
    mov bl,[si+6]
    mov cl,4
    shl bx,cl
    xor ax,ax
    mov al,[si+7]
    shl ax,1
    shl ax,1
    add bx,ax
    lea si,[enemy_art_table+bx]
    cmp bx,16
    jae sinking_regular_desc
    call load_boss_desc
    jmp sinking_desc_ready
sinking_regular_desc:
    cmp bx,80
    jb sinking_standard_desc
    call load_carrier_desc
    jmp sinking_desc_ready
sinking_standard_desc:
    call load_sprite_desc
sinking_desc_ready:
    cmp dl,32
    jae sinking_draw
    mov byte ptr [sprite_fade],1
    cmp dl,18
    jae sinking_draw
    mov byte ptr [sprite_fade],2
sinking_draw:
    call blit_sprite
    mov byte ptr [sprite_fade],0
    pop cx
    pop si
draw_effect_next:
    add si,FX_SIZE
    dec cx
    jz draw_effect_done
    jmp draw_effect_loop
draw_effect_done:
    ret

# AX/BX point against the actual oriented enemy hull; carry means hit.
enemy_hit:
    push ax
    push bx
    push cx
    push dx
    call enemy_extents
    sub ax,[si+2]
    jns point_enemy_x
    neg ax
point_enemy_x:
    cmp ax,[water_rx]
    ja point_enemy_miss
    sub bx,[si+4]
    jns point_enemy_y
    neg bx
point_enemy_y:
    cmp bx,[water_ry]
    ja point_enemy_miss
    stc
    jmp point_enemy_done
point_enemy_miss:
    clc
point_enemy_done:
    pop dx
    pop cx
    pop bx
    pop ax
    ret
player_hit:
    push ax
    push bx
    push cx
    push dx
    push di
    sub ax,[player_x]
    add ax,12
    cmp ax,23
    ja point_player_miss
    sub bx,[player_y]
    add bx,12
    cmp bx,23
    ja point_player_miss
    mov cx,ax
    xor ax,ax
    mov al,[player_dir]
    mov dx,48
    mul dx
    mov di,ax
    shl bx,1
    add di,bx
    xor ax,ax
    mov al,[player_hull_rows+di]
    cmp cx,ax
    jb point_player_miss
    mov al,[player_hull_rows+di+1]
    cmp cx,ax
    ja point_player_miss
    stc
    jmp point_player_done
point_player_miss:
    clc
point_player_done:
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret

enemy_damage:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    mov al,6
    call voice_request
    mov al,[damage_amount]
    cmp [si+7],al
    jbe enemy_sink
    sub [si+7],al
    cmp si,[boss_ptr]
    jne enemy_damage_fire
    mov al,[si+7]
    mov [boss_hp],al
    mov ah,[si+22]
    shr ah,1
    cmp al,ah
    ja enemy_damage_fire
    cmp byte ptr [boss_phase],0
    jne enemy_damage_fire
    mov byte ptr [boss_phase],1
    mov word ptr [tactic_timer],1
enemy_damage_fire:
    cmp byte ptr [si+1],1
    je check_deck_fire
    cmp byte ptr [si+1],2
    jne enemy_damage_flash
check_deck_fire:
    cmp byte ptr [si+7],1
    jne enemy_damage_flash
    mov byte ptr [si+23],1
    mov word ptr [tactic_timer],1
enemy_damage_flash:
    mov ax,[si+2]
    mov [impact_x],ax
    mov ax,[si+4]
    mov [impact_y],ax
    call blast_impact
    jmp enemy_damage_done
enemy_sink:
    cmp byte ptr [si+1],1
    jbe sink_leader_lost
    cmp byte ptr [si+1],5
    jne sink_leader_ready
sink_leader_lost:
    mov word ptr [tactic_timer],1
sink_leader_ready:
    mov byte ptr [si],0
    mov byte ptr [si+7],0
    inc byte ptr [score]
    mov ax,[si+2]
    mov bx,[si+4]
    mov dl,[si+1]
    mov [fx_rank],dl
    mov dl,[si+6]
    mov [fx_heading],dl
    mov byte ptr [fx_kind],6
    mov byte ptr [fx_life],40
    cmp si,[boss_ptr]
    jne sinking_effect_ready
    mov byte ptr [fx_life],48
sinking_effect_ready:
    call effect_add
    mov ax,[si+2]
    mov [impact_x],ax
    mov ax,[si+4]
    mov [impact_y],ax
    call blast_impact
    cmp si,[boss_ptr]
    jne sink_regular
    mov byte ptr [boss_hp],0
    mov word ptr [boss_ptr],0
    mov ax,[si+2]
    sub ax,20
    mov bx,[si+4]
    mov byte ptr [fx_kind],1
    mov byte ptr [fx_life],32
    call effect_add
    add ax,40
    call effect_add
sink_regular:
    mov ax,[impact_x]
    mov bx,[impact_y]
    mov dl,SFX_BLAST
    call sound_at
    call bonus_drop
enemy_damage_done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

player_damage:
    cmp byte ptr [player_invul],0
    jne player_damage_done
    cmp byte ptr [lives],0
    je player_damage_done
    mov ax,[player_x]
    mov [impact_x],ax
    mov ax,[player_y]
    mov [impact_y],ax
    call blast_impact
    mov al,SFX_BLAST
    call sound_event
    dec byte ptr [lives]
    jz player_game_over
    call player_respawn
    ret
player_game_over:
    mov byte ptr [screen_state],1
player_damage_done:
    ret
harbor_damage:
    cmp byte ptr [harbor_hp],0
    je harbor_damage_done
    dec byte ptr [harbor_hp]
    mov al,1
    call voice_request
    cmp byte ptr [harbor_hp],0
    jne harbor_damage_done
    mov byte ptr [screen_state],1
harbor_damage_done:
    ret

weapons_tick:
    cmp byte ptr [auto_fire],0
    jne weapon_shift
    cmp byte ptr [key_state+0x2a],0
    jne weapon_shift
    cmp byte ptr [key_state+0x36],0
    jne weapon_shift
    mov byte ptr [shift_latch],0
    ret
weapon_shift:
    cmp byte ptr [rocket_charge],0
    je weapon_gun
    cmp byte ptr [shift_latch],0
    jne weapon_gun
    cmp byte ptr [rocket_on],0
    jne weapon_gun
    call rocket_acquire
    cmp word ptr [rocket_target],0
    je weapon_gun
    mov byte ptr [rocket_charge],0
    mov byte ptr [rocket_on],1
    mov word ptr [rocket_age],0
    mov al,[player_dir]
    mov [rocket_dir],al
    mov ax,[player_x]
    mov [rocket_x],ax
    mov ax,[player_y]
    mov [rocket_y],ax
    mov byte ptr [rocket_height],0
    mov al,SFX_ROCKET
    call sound_event
    mov byte ptr [shift_latch],1
    mov byte ptr [shell_reload],20
    ret
weapon_gun:
    mov byte ptr [shift_latch],1
    cmp byte ptr [shell_reload],0
    jne weapon_done
    # One active player shell, preserving the original deliberate gun rhythm.
    mov di,offset shots
    mov cx,SHOT_COUNT
weapon_find_shell:
    cmp byte ptr [di],0
    je weapon_shell_next
    cmp byte ptr [di+13],0
    je weapon_done
weapon_shell_next:
    add di,SHOT_SIZE
    loop weapon_find_shell
    call turret_mount
    xor si,si
    mov bl,[turret_dir]
    xor bh,bh
    shl bx,1
    mov ax,[gun_x+bx]
    mov cx,3
    sar ax,cl
    add ax,[turret_mount_x]
    mov si,ax
    mov ax,[gun_y+bx]
    sar ax,cl
    add ax,[turret_mount_y]
    mov bx,ax
    mov ax,si
    mov dl,[turret_dir]
    add dl,4
    shr dl,cl
    and dl,7
    mov byte ptr [shot_owner],0
    mov byte ptr [shot_type],6
    mov word ptr [shot_life],64
    call shot_create
    mov byte ptr [shell_reload],18
    mov al,SFX_GUN
    call sound_event
weapon_done:
    ret

# AX/BX world position, DL direction; type, ownership and life in scratch globals.
shot_create:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    mov di,offset shots
    mov cx,SHOT_COUNT
shot_find:
    cmp byte ptr [shot_owner],0
    je shot_slot_test
    cmp di,offset shots+(SHOT_COUNT-1)*SHOT_SIZE
    je shot_create_done
shot_slot_test:
    cmp byte ptr [di],0
    je shot_place
    add di,SHOT_SIZE
    loop shot_find
    jmp shot_create_done
shot_place:
    cmp byte ptr [shot_owner],0
    je shot_muzzle_effect
    cmp byte ptr [shot_type],2
    je shot_muzzle_effect
    cmp byte ptr [shot_type],3
    je shot_muzzle_effect
    xor dh,dh
    mov si,dx
    shl si,1
    mov cx,[step_x+si]
    shl cx,1
    shl cx,1
    cmp byte ptr [shot_owner],0
    je muzzle_x_ready
    cmp byte ptr [shot_type],5
    jne muzzle_x_ready
    cmp word ptr [shot_life],134
    # Match the heavy boss shell's preserved range at its slower speed.
    jne muzzle_x_ready
    mov bp,cx
    shl cx,1
    add cx,bp
muzzle_x_ready:
    add ax,cx
    mov cx,[step_y+si]
    shl cx,1
    shl cx,1
    cmp byte ptr [shot_owner],0
    je muzzle_y_ready
    cmp byte ptr [shot_type],5
    jne muzzle_y_ready
    cmp word ptr [shot_life],134
    jne muzzle_y_ready
    mov bp,cx
    shl cx,1
    add cx,bp
muzzle_y_ready:
    add bx,cx
shot_muzzle_effect:
    cmp byte ptr [shot_type],3
    je shot_no_muzzle_effect
    mov byte ptr [fx_kind],4
    mov byte ptr [fx_life],3
    cmp byte ptr [shot_type],1
    jne shot_add_muzzle
    mov byte ptr [fx_kind],0
    mov byte ptr [fx_life],8
shot_add_muzzle:
    call effect_add
shot_no_muzzle_effect:
    mov byte ptr [di],1
    mov cl,[shot_type]
    mov [di+1],cl
    mov cl,[shot_owner]
    mov [di+13],cl
    mov [di+12],dl
    mov cl,3
    shl ax,cl
    shl bx,cl
    mov [di+2],ax
    mov [di+4],bx
    mov ax,[shot_life]
    mov [di+10],ax
    mov byte ptr [di+18],0
    mov byte ptr [di+19],0
    xor dh,dh
    mov si,dx
    shl si,1
    mov ax,[step_x+si]
    mov bx,[step_y+si]
    mov cl,3
    shl ax,cl
    shl bx,cl
    cmp byte ptr [shot_type],1
    jne shot_velocity
    call torpedo_velocity
    xchg ax,bx
    call torpedo_velocity
    xchg ax,bx
shot_velocity:
    cmp byte ptr [shot_owner],1
    jne shot_store_velocity
    cmp byte ptr [shot_type],0
    je shot_slow_cannon
    cmp byte ptr [shot_type],5
    jne shot_store_velocity
shot_slow_cannon:
    mov dx,ax
    sar dx,1
    sar dx,1
    sub ax,dx
    mov dx,bx
    sar dx,1
    sar dx,1
    sub bx,dx
shot_store_velocity:
    mov [di+6],ax
    mov [di+8],bx
    cmp byte ptr [shot_type],6
    jne shot_shore_velocity
    call player_gun_velocity
    jmp shot_not_player_gun
shot_shore_velocity:
    cmp byte ptr [shot_type],7
    jne shot_not_player_gun
    mov ax,[target_x]
    sub ax,[di+2]
    # Position in the shot is fixed-point; obtain the exact shore origin.
    mov bx,[harbor_index]
    mov ax,[target_x]
    sub ax,[harbor_guns+bx]
    mov [delta_x],ax
    mov bx,[target_y]
    sub bx,456
    mov [delta_y],bx
    call pilot_distance
    or ax,ax
    jz shot_not_player_gun
    mov [turret_norm],ax
    mov ax,[delta_x]
    mov cl,5
    shl ax,cl
    cwd
    idiv word ptr [turret_norm]
    mov [di+6],ax
    mov ax,[delta_y]
    shl ax,cl
    cwd
    idiv word ptr [turret_norm]
    mov [di+8],ax
shot_not_player_gun:
    cmp byte ptr [shot_type],2
    je shot_ballistic
    cmp byte ptr [shot_type],3
    jne shot_create_done
shot_ballistic:
    cmp byte ptr [shot_type],2
    jne shot_ballistic_time_ready
    # Flight time grows with distance. Maximum mortar component: 2.5px/tick.
    mov ax,[target_x]
    mov cl,3
    shl ax,cl
    sub ax,[di+2]
    jns mortar_x_abs
    neg ax
mortar_x_abs:
    mov bx,ax
    mov ax,[target_y]
    shl ax,cl
    sub ax,[di+4]
    jns mortar_y_abs
    neg ax
mortar_y_abs:
    cmp ax,bx
    jae mortar_distance
    mov ax,bx
mortar_distance:
    add ax,19
    xor dx,dx
    mov bx,20
    div bx
    cmp ax,48
    jae mortar_time_min
    mov ax,48
mortar_time_min:
    mov [di+10],ax
shot_ballistic_time_ready:
    mov ax,[target_x]
    mov [di+14],ax
    mov cl,3
    shl ax,cl
    sub ax,[di+2]
    cwd
    idiv word ptr [di+10]
    mov [di+6],ax
    mov ax,[target_y]
    mov [di+16],ax
    shl ax,cl
    sub ax,[di+4]
    cwd
    idiv word ptr [di+10]
    mov [di+8],ax
shot_create_done:
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
torpedo_velocity:
    test ax,ax
    jz torpedo_velocity_done
    js torpedo_velocity_negative
    shr ax,1
    add ax,4
    ret
torpedo_velocity_negative:
    sar ax,1
    sub ax,4
torpedo_velocity_done:
    ret

shots_tick:
    mov di,offset shots
    mov cx,SHOT_COUNT
shot_tick_loop:
    cmp byte ptr [di],0
    je shot_tick_next
    push cx
    cmp byte ptr [di+1],4
    jne shot_not_homing
    test byte ptr [tick_count],7
    jnz shot_not_homing
    mov ax,[di+2]
    mov bx,[di+4]
    mov cl,3
    shr ax,cl
    shr bx,cl
    mov dx,[player_x]
    mov [target_x],dx
    mov dx,[player_y]
    mov [target_y],dx
    call aim_at
    mov al,[aim_dir]
    mov [di+12],al
    xor bx,bx
    mov bl,al
    shl bx,1
    mov ax,[step_x+bx]
    mov dx,[step_y+bx]
    mov cl,3
    shl ax,cl
    shl dx,cl
    mov [di+6],ax
    mov [di+8],dx
shot_not_homing:
    mov ax,[di+6]
    add [di+2],ax
    mov ax,[di+8]
    add [di+4],ax
    inc byte ptr [di+18]
    mov ax,[di+2]
    mov bx,[di+4]
    mov cl,3
    sar ax,cl
    sar bx,cl
    mov [impact_x],ax
    mov [impact_y],bx
    cmp byte ptr [di+1],4
    jne shot_no_smoke
    test byte ptr [tick_count],3
    jnz shot_no_smoke
    mov byte ptr [fx_kind],2
    mov byte ptr [fx_life],10
    call effect_add
shot_no_smoke:
    cmp ax,16
    jb shot_expire
    cmp ax,751
    ja shot_expire
    cmp bx,0
    jl shot_expire
    cmp bx,495
    ja shot_expire
    dec word ptr [di+10]
    jz shot_land
    cmp byte ptr [di+1],2
    je shot_high_cover
    cmp byte ptr [di+1],3
    je shot_high_cover
    cmp byte ptr [di+1],4
    je shot_rocket_cover
    push ax
    call tile_at
    cmp al,21
    je shot_hits_port_pop
    cmp al,4
    pop ax
    jae shot_blast
    jmp shot_collision
shot_high_cover:
    push ax
    call tile_at
    cmp al,25
    pop ax
    jae shot_blast
    jmp shot_tick_pop
shot_rocket_cover:
    push ax
    call tile_at
    cmp al,25
    pop ax
    jae shot_blast
    jmp shot_collision
shot_collision:
    cmp byte ptr [di+13],1
    jne shot_player_enemies
    call player_hit
    jnc shot_tick_pop
    call player_damage
    jmp shot_blast
shot_hits_port_pop:
    pop ax
    cmp byte ptr [di+13],1
    jne shot_blast
    call harbor_damage
    jmp shot_blast
shot_player_enemies:
    mov si,offset enemies
    mov cx,EN_COUNT
shot_enemy_test:
    cmp byte ptr [si],0
    je shot_enemy_next
    call enemy_hit
    jnc shot_enemy_next
    mov byte ptr [damage_amount],1
    call enemy_damage
    jmp shot_blast
shot_enemy_next:
    add si,EN_SIZE
    loop shot_enemy_test
    call shot_hit_plane
    jc shot_blast
    jmp shot_tick_pop
shot_land:
    cmp byte ptr [di+1],2
    je shot_bomb_impact
    cmp byte ptr [di+1],3
    je shot_bomb_impact
    call water_impact
    jmp shot_expire
shot_bomb_impact:
    mov ax,[di+14]
    mov bx,[di+16]
    mov [impact_x],ax
    mov [impact_y],bx
    call player_hit
    jnc shot_bomb_port
    call player_damage
    jmp shot_blast
shot_bomb_port:
    cmp byte ptr [di+13],1
    jne shot_blast
    sub ax,400
    add ax,12
    cmp ax,24
    ja shot_blast
    cmp bx,476
    jb shot_blast
    call harbor_damage
shot_blast:
    call blast_impact
shot_expire:
    mov byte ptr [di],0
shot_tick_pop:
    pop cx
shot_tick_next:
    add di,SHOT_SIZE
    dec cx
    jz shots_done
    jmp shot_tick_loop
shots_done:
    ret

draw_shots:
    mov si,offset shots
    mov cx,SHOT_COUNT
draw_shot_loop:
    cmp byte ptr [si],0
    je draw_shot_next
    push cx
    mov ax,[si+2]
    mov bx,[si+4]
    mov cl,3
    shr ax,cl
    shr bx,cl
    mov [sprite_x],ax
    mov [sprite_y],bx
    xor bx,bx
    mov bl,[si+12]
    shl bx,1
    mov ax,[shell_gfx_table+bx]
    mov [sprite_ptr],ax
    cmp byte ptr [si+1],1
    je draw_torpedo
    cmp byte ptr [si+1],4
    je draw_enemy_rocket
    cmp byte ptr [si+1],2
    je draw_ballistic
    cmp byte ptr [si+1],3
    je draw_ballistic
    cmp byte ptr [si+1],5
    jne draw_standard_shell
    mov word ptr [sprite_ptr],offset gfx_heavy_shell
draw_standard_shell:
    jmp draw_shot_one
draw_torpedo:
    mov ax,[torpedo_gfx_table+bx]
    mov [sprite_ptr],ax
    jmp draw_shot_one
draw_enemy_rocket:
    mov ax,[rocket_gfx_table+bx]
    mov [sprite_ptr],ax
    jmp draw_shot_one
draw_ballistic:
    mov word ptr [sprite_ptr],offset gfx_mortar
    mov ax,[si+10]
    cmp byte ptr [si+1],3
    je draw_ballistic_height
    mov bl,[si+18]
    xor bh,bh
    cmp ax,bx
    jbe draw_ballistic_height
    mov ax,bx
draw_ballistic_height:
    shr ax,1
    cmp ax,24
    jbe draw_ballistic_arc_ready
    mov ax,24
draw_ballistic_arc_ready:
    sub [sprite_y],ax
draw_shot_one:
    mov byte ptr [sprite_color],3
    call draw_sprite_world
    cmp byte ptr [si+1],2
    je draw_shot_warning
    cmp byte ptr [si+1],3
    jne draw_shot_warning_done
draw_shot_warning:
    cmp word ptr [si+10],48
    ja draw_shot_warning_done
    mov ax,[si+14]
    mov [sprite_x],ax
    mov ax,[si+16]
    mov [sprite_y],ax
    mov word ptr [sprite_ptr],offset gfx_ring
    mov byte ptr [sprite_color],2
    call draw_sprite_world
draw_shot_warning_done:
    pop cx
draw_shot_next:
    add si,SHOT_SIZE
    dec cx
    jz draw_shots_done
    jmp draw_shot_loop
draw_shots_done:
    ret

enemy_fire:
    push ax
    push bx
    push cx
    push dx
    push di
    mov ax,[player_x]
    mov bx,[player_y]
    mov [target_x],ax
    mov [target_y],bx
    sub ax,[si+2]
    jns enemy_fire_absx
    neg ax
enemy_fire_absx:
    sub bx,[si+4]
    jns enemy_fire_absy
    neg bx
enemy_fire_absy:
    add ax,bx
    cmp byte ptr [si+1],0
    je bismarck_fire
    cmp ax,80
    jbe enemy_target_ready
    push ax
    mov ax,400
    mov bx,488
    mov [target_x],ax
    mov [target_y],bx
    sub ax,[si+2]
    jns port_fire_xabs
    neg ax
port_fire_xabs:
    sub bx,[si+4]
    jns port_fire_yabs
    neg bx
port_fire_yabs:
    add ax,bx
    cmp ax,200
    pop ax
    jbe enemy_no_lead
    cmp ax,240
    ja enemy_fire_done
    mov ax,[player_x]
    mov [target_x],ax
    mov ax,[player_y]
    mov [target_y],ax
enemy_target_ready:
    cmp byte ptr [level],3
    jb enemy_no_lead
    mov ax,[player_vx]
    add [target_x],ax
    mov ax,[player_vy]
    add [target_y],ax
enemy_no_lead:
    mov ax,[si+2]
    mov bx,[si+4]
    call aim_at
    mov dl,[aim_dir]
    mov byte ptr [shot_owner],1
    mov byte ptr [shot_type],0
    mov word ptr [shot_life],86
    cmp byte ptr [si+1],1
    je flagship_fire
    cmp byte ptr [si+1],2
    je heavy_cruiser_fire
    cmp byte ptr [si+1],3
    je light_cruiser_fire
    cmp byte ptr [si+13],2
    jne ordinary_shell
    mov byte ptr [shot_type],1
    mov word ptr [shot_life],96
ordinary_shell:
    call shot_create
    jmp enemy_salvo_sound
light_cruiser_fire:
    test dl,2
    jnz light_salvo_horizontal
    sub ax,3
    call shot_create
    add ax,6
    call shot_create
    jmp enemy_salvo_sound
light_salvo_horizontal:
    sub bx,3
    call shot_create
    add bx,6
    call shot_create
    jmp enemy_salvo_sound
heavy_cruiser_fire:
    mov byte ptr [shot_type],5
    mov word ptr [shot_life],110
    test byte ptr [si+6],1
    jnz heavy_salvo_horizontal
    sub bx,8
    call shot_create
    add bx,16
    call shot_create
    jmp heavy_torpedo
heavy_salvo_horizontal:
    sub ax,8
    call shot_create
    add ax,16
    call shot_create
heavy_torpedo:
    test byte ptr [tick_count],64
    jnz enemy_salvo_sound
    mov ax,[si+2]
    mov bx,[si+4]
    mov byte ptr [shot_type],1
    mov word ptr [shot_life],120
    call shot_create
    jmp enemy_salvo_sound
flagship_fire:
    # Fore and aft broadside turrets traverse independently from the hull.
    mov byte ptr [shot_type],5
    mov word ptr [shot_life],112
    test byte ptr [si+6],1
    jnz flagship_horizontal
    cmp dl,0
    je ordinary_shell
    cmp dl,4
    je ordinary_shell
    sub bx,14
    call shot_create
    add bx,14
    call shot_create
    add bx,14
    call shot_create
    jmp enemy_salvo_sound
flagship_horizontal:
    cmp dl,2
    je ordinary_shell
    cmp dl,6
    je ordinary_shell
    sub ax,14
    call shot_create
    add ax,14
    call shot_create
    add ax,14
    call shot_create
    jmp enemy_salvo_sound
bismarck_fire:
    cmp ax,560
    ja enemy_fire_done
    mov ax,[si+2]
    mov bx,[si+4]
    call aim_at
    mov dl,[aim_dir]
    mov byte ptr [shot_owner],1
    mov byte ptr [shot_type],5
    mov word ptr [shot_life],134
    sub ax,84
    call shot_create
    add ax,37
    call shot_create
    add ax,93
    call shot_create
    add ax,37
    call shot_create
    sub ax,91
    mov byte ptr [shot_type],2
    mov word ptr [shot_life],32
    call shot_create
    add ax,16
    call shot_create
    sub ax,20
    mov byte ptr [shot_type],4
    mov word ptr [shot_life],120
    call shot_create
    add ax,24
    call shot_create
enemy_salvo_sound:
    mov dl,SFX_GUN
    cmp byte ptr [shot_type],5
    jne salvo_sound_ready
    mov dl,SFX_HEAVY
salvo_sound_ready:
    mov ax,[si+2]
    mov bx,[si+4]
    call sound_at
enemy_fire_done:
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret

rocket_acquire:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    mov word ptr [rocket_target],0
    mov word ptr [best_distance],0xffff
    mov word ptr [best_distance+2],0xffff
    mov si,offset enemies
    mov cx,EN_COUNT
rocket_nearest:
    cmp byte ptr [si],0
    je rocket_nearest_next
    push cx
    mov ax,[si+2]
    sub ax,[player_x]
    imul ax
    mov bp,ax
    mov di,dx
    mov ax,[si+4]
    sub ax,[player_y]
    imul ax
    add ax,bp
    adc dx,di
    cmp dx,[best_distance+2]
    ja rocket_nearest_pop
    jb rocket_nearest_store
    cmp ax,[best_distance]
    jae rocket_nearest_pop
rocket_nearest_store:
    mov [best_distance],ax
    mov [best_distance+2],dx
    mov [rocket_target],si
rocket_nearest_pop:
    pop cx
rocket_nearest_next:
    add si,EN_SIZE
    loop rocket_nearest
    mov si,offset planes
    mov cx,PLANE_COUNT
rocket_nearest_plane:
    cmp byte ptr [si],0
    je rocket_plane_next
    push cx
    mov ax,[si+2]
    sub ax,[player_x]
    imul ax
    mov bp,ax
    mov di,dx
    mov ax,[si+4]
    sub ax,[player_y]
    imul ax
    add ax,bp
    adc dx,di
    cmp dx,[best_distance+2]
    ja rocket_plane_pop
    jb rocket_plane_store
    cmp ax,[best_distance]
    jae rocket_plane_pop
rocket_plane_store:
    mov [best_distance],ax
    mov [best_distance+2],dx
    mov [rocket_target],si
rocket_plane_pop:
    pop cx
rocket_plane_next:
    add si,PLANE_SIZE
    loop rocket_nearest_plane
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

rocket_tick:
    cmp byte ptr [rocket_on],0
    je rocket_tick_done
    inc word ptr [rocket_age]
    cmp word ptr [rocket_age],12
    ja rocket_cruise
    mov ax,[rocket_age]
    shl ax,1
    mov [rocket_height],al
    jmp rocket_smoke
rocket_cruise:
    mov si,[rocket_target]
    cmp si,0
    je rocket_retarget
    cmp byte ptr [si],0
    jne rocket_target_live
rocket_retarget:
    call rocket_acquire
    mov si,[rocket_target]
    cmp si,0
    je rocket_fizzle
rocket_target_live:
    mov ax,[si+2]
    mov [target_x],ax
    mov ax,[si+4]
    mov [target_y],ax
    mov ax,[rocket_x]
    mov bx,[rocket_y]
    call aim_at
    mov ax,[delta_x]
    test ax,ax
    jns rocket_dx_abs
    neg ax
rocket_dx_abs:
    mov bx,[delta_y]
    test bx,bx
    jns rocket_dy_abs
    neg bx
rocket_dy_abs:
    add ax,bx
    cmp ax,10
    jbe rocket_hit
    mov byte ptr [rocket_height],24
    cmp ax,48
    ja rocket_turn
    shr ax,1
    mov [rocket_height],al
rocket_turn:
    test byte ptr [tick_count],1
    jnz rocket_move
    mov al,[aim_dir]
    sub al,[rocket_dir]
    and al,7
    jz rocket_move
    cmp al,4
    ja rocket_turn_left
    inc byte ptr [rocket_dir]
    jmp rocket_dir_wrap
rocket_turn_left:
    dec byte ptr [rocket_dir]
rocket_dir_wrap:
    and byte ptr [rocket_dir],7
rocket_move:
    xor bx,bx
    mov bl,[rocket_dir]
    shl bx,1
    mov ax,[rocket_step_x+bx]
    add [rocket_x],ax
    mov ax,[rocket_step_y+bx]
    add [rocket_y],ax
rocket_smoke:
    test byte ptr [tick_count],1
    jnz rocket_tick_done
    mov ax,[rocket_x]
    mov bx,[rocket_y]
    xor dx,dx
    mov dl,[rocket_height]
    sub bx,dx
    mov byte ptr [fx_kind],2
    mov byte ptr [fx_life],12
    call effect_add
    cmp word ptr [rocket_age],500
    ja rocket_fizzle
rocket_tick_done:
    ret
rocket_hit:
    cmp si,offset planes
    jae rocket_hit_plane
    mov al,[si+7]
    cmp byte ptr [si+1],0
    je rocket_boss_damage
    cmp byte ptr [si+1],5
    jne rocket_damage_ready
rocket_boss_damage:
    mov al,3
rocket_damage_ready:
    mov [damage_amount],al
    call enemy_damage
    mov byte ptr [rocket_on],0
    ret
rocket_hit_plane:
    mov byte ptr [si],0
    mov ax,[si+2]
    mov [impact_x],ax
    mov ax,[si+4]
    sub ax,16
    mov [impact_y],ax
    call blast_impact
    mov byte ptr [rocket_on],0
    ret
rocket_fizzle:
    mov ax,[rocket_x]
    mov [impact_x],ax
    mov ax,[rocket_y]
    mov [impact_y],ax
    call water_impact
    mov byte ptr [rocket_on],0
    ret
draw_rocket:
    cmp byte ptr [rocket_on],0
    je draw_rocket_done
    mov ax,[rocket_x]
    mov [sprite_x],ax
    mov ax,[rocket_y]
    xor bx,bx
    mov bl,[rocket_height]
    sub ax,bx
    mov [sprite_y],ax
    xor bx,bx
    mov bl,[rocket_dir]
    shl bx,1
    mov ax,[rocket_gfx_table+bx]
    mov [sprite_ptr],ax
    mov byte ptr [sprite_color],3
    call draw_sprite_world
draw_rocket_done:
    ret

bonus_drop:
    inc byte ptr [drop_counter]
    mov al,[drop_counter]
    test al,1
    jz bonus_drop_done
    mov di,offset bonuses
    mov cx,BONUS_COUNT
bonus_find:
    cmp byte ptr [di],0
    je bonus_place
    add di,BONUS_SIZE
    loop bonus_find
    ret
bonus_place:
    mov byte ptr [di],1
    mov ax,[si+2]
    mov [di+2],ax
    mov ax,[si+4]
    mov [di+4],ax
    mov word ptr [di+6],900
    mov al,[drop_counter]
    and al,2
    shr al,1
    mov [di+1],al
bonus_drop_done:
    ret
bonuses_tick:
    mov di,offset bonuses
    mov cx,BONUS_COUNT
bonus_tick_loop:
    cmp byte ptr [di],0
    je bonus_tick_next
    dec word ptr [di+6]
    jz bonus_expire
    mov ax,[di+2]
    sub ax,[player_x]
    jns bonus_xabs
    neg ax
bonus_xabs:
    cmp ax,16
    ja bonus_tick_next
    mov ax,[di+4]
    sub ax,[player_y]
    jns bonus_yabs
    neg ax
bonus_yabs:
    cmp ax,16
    ja bonus_tick_next
    cmp byte ptr [di+1],0
    jne bonus_extra_life
    mov byte ptr [rocket_charge],1
    # Holding fire while collecting a crate does not accidentally spend it.
    cmp byte ptr [key_state+0x2a],0
    jne bonus_set_shift_latch
    cmp byte ptr [key_state+0x36],0
    je bonus_remove
bonus_set_shift_latch:
    mov byte ptr [shift_latch],1
    jmp bonus_remove
bonus_extra_life:
    cmp byte ptr [lives],9
    jae bonus_remove
    inc byte ptr [lives]
bonus_remove:
    mov al,SFX_PICKUP
    call sound_event
bonus_expire:
    mov byte ptr [di],0
bonus_tick_next:
    add di,BONUS_SIZE
    loop bonus_tick_loop
    ret
draw_bonuses:
    mov si,offset bonuses
    mov cx,BONUS_COUNT
draw_bonus_loop:
    cmp byte ptr [si],0
    je draw_bonus_next
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    test byte ptr [tick_count],8
    jz bonus_not_bob
    dec ax
bonus_not_bob:
    mov [sprite_y],ax
    mov word ptr [sprite_ptr],offset gfx_bonus_rocket
    cmp byte ptr [si+1],0
    je bonus_gfx_ready
    mov word ptr [sprite_ptr],offset gfx_life
bonus_gfx_ready:
    mov byte ptr [sprite_color],3
    call draw_sprite_world
draw_bonus_next:
    add si,BONUS_SIZE
    loop draw_bonus_loop
    ret

mine_tick:
    cmp byte ptr [mine_on],0
    jne mine_check
    cmp byte ptr [key_state+0x1d],0
    je mine_done
    mov ax,[player_x]
    mov bx,[player_y]
    xor di,di
    mov dl,[player_dir]
    xor dh,dh
    mov di,dx
    shl di,1
    mov dx,[drive_x+di]
    sar dx,1
    sub ax,dx
    mov dx,[drive_y+di]
    sar dx,1
    sub bx,dx
    push ax
    call tile_at
    cmp al,4
    pop ax
    jae mine_done
    mov [mine_x],ax
    mov [mine_y],bx
    mov byte ptr [mine_on],1
    mov byte ptr [mine_arm],24
    mov al,SFX_MINE
    call sound_event
mine_check:
    cmp byte ptr [mine_arm],0
    je mine_armed
    dec byte ptr [mine_arm]
    ret
mine_armed:
    mov si,offset enemies
    mov cx,EN_COUNT
mine_enemy_loop:
    cmp byte ptr [si],0
    je mine_enemy_next
    mov ax,[mine_x]
    mov bx,[mine_y]
    call enemy_hit
    jnc mine_enemy_next
    mov byte ptr [damage_amount],3
    call enemy_damage
    mov byte ptr [mine_on],0
    ret
mine_enemy_next:
    add si,EN_SIZE
    loop mine_enemy_loop
    mov ax,[mine_x]
    mov bx,[mine_y]
    call player_hit
    jnc mine_done
    mov byte ptr [mine_on],0
    call player_damage
mine_done:
    ret

player_collision_tick:
    cmp byte ptr [player_invul],0
    jne ram_done
    mov si,offset enemies
    mov cx,EN_COUNT
ram_loop:
    cmp byte ptr [si],0
    je ram_next
    call enemy_extents
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    mov ax,[water_rx]
    add ax,[player_rx+bx]
    mov dx,[player_x]
    sub dx,[si+2]
    jns ram_xabs
    neg dx
ram_xabs:
    cmp dx,ax
    jae ram_next
    mov ax,[water_ry]
    add ax,[player_ry+bx]
    mov dx,[player_y]
    sub dx,[si+4]
    jns ram_yabs
    neg dx
ram_yabs:
    cmp dx,ax
    jae ram_next
    mov byte ptr [damage_amount],1
    call enemy_damage
    call player_damage
    ret
ram_next:
    add si,EN_SIZE
    loop ram_loop
ram_done:
    ret
