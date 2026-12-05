# World geometry and firing solutions. Distances use 1/8 world units so squares
# fit a 16-bit register throughout the 768x512 chart.
command_tile:
    push bx
    push cx
    cmp ax,768
    jae command_tile_out
    cmp bx,0
    jl command_tile_north_sea
    cmp bx,512
    jae command_tile_out
    mov cl,4
    shr ax,cl
    shr bx,cl
    mov cx,bx
    shl bx,1
    add bx,cx
    mov cl,4
    shl bx,cl
    add bx,ax
    mov al,[command_map+bx]
    jmp command_tile_done
command_tile_out:
    mov al,4
    jmp command_tile_done
command_tile_north_sea:
    cmp bx,-128
    jl command_tile_out
    xor al,al
command_tile_done:
    pop cx
    pop bx
    ret
command_distance_sq:
    mov cl,3
    sar ax,cl
    sar bx,cl
    mov cx,ax
    mov ax,bx
    imul ax
    mov bx,ax
    mov ax,cx
    imul ax
    add ax,bx
    ret
command_order:
    xor ax,ax
    mov al,[cmd_sel_x]
    mov cl,6
    shl ax,cl
    add ax,32
    mov [cmd_order_x],ax
    xor ax,ax
    mov al,[cmd_sel_y]
    shl ax,cl
    add ax,32
    mov [cmd_order_y],ax
    mov byte ptr [cmd_lock],255
    mov si,offset cmd_enemies
    xor di,di
command_lock_scan:
    cmp byte ptr [si],0
    je command_lock_next
    cmp byte ptr [si+18],0
    je command_lock_next
    mov ax,[si+14]
    shr ax,cl
    cmp al,[cmd_sel_x]
    jne command_lock_next
    mov ax,[si+16]
    shr ax,cl
    cmp al,[cmd_sel_y]
    jne command_lock_next
    mov ax,di
    mov [cmd_lock],al
    cmp byte ptr [cmd_weapon],2
    jne command_lock_ready
    mov ax,[si+14]
    mov [cmd_order_x],ax
    mov ax,[si+16]
    mov [cmd_order_y],ax
command_lock_ready:
    jmp command_order_range
command_lock_next:
    add si,CE_SIZE
    inc di
    cmp di,4
    jb command_lock_scan
command_order_range:
    mov ax,[cmd_order_x]
    sub ax,[cmd_bb_x]
    mov bx,[cmd_order_y]
    sub bx,COMMAND_BB_Y
    call command_distance_sq
    call command_measure_distance
    xor bx,bx
    mov bl,[cmd_weapon]
    shl bx,1
    mov byte ptr [cmd_in_range],0
    mov byte ptr [cmd_too_close],0
    cmp ax,[cmd_min_range_sq+bx]
    jae command_order_max_range
    mov byte ptr [cmd_too_close],1
    jmp command_order_trace
command_order_max_range:
    cmp ax,[cmd_range_sq+bx]
    ja command_order_trace
    mov byte ptr [cmd_in_range],1
command_order_trace:
    mov ax,[cmd_bb_x]
    mov [cmd_origin_x],ax
    mov word ptr [cmd_origin_y],COMMAND_BB_Y+28
    cmp byte ptr [cmd_weapon],2
    jne command_order_origin
    add word ptr [cmd_origin_x],24
    mov word ptr [cmd_origin_y],COMMAND_BB_Y
command_order_origin:
    mov ax,[cmd_origin_x]
    mov [cmd_trace_from_x],ax
    mov ax,[cmd_origin_y]
    mov [cmd_trace_from_y],ax
    mov ax,[cmd_order_x]
    mov [cmd_trace_to_x],ax
    mov ax,[cmd_order_y]
    mov [cmd_trace_to_y],ax
    mov al,[cmd_weapon]
    mov [cmd_trace_kind],al
    mov byte ptr [cmd_trace_record],1
    call command_trace
    mov al,[cmd_trace_hit]
    mov [cmd_blocked],al
    mov ax,[cmd_trace_hit_x]
    mov [cmd_block_x],ax
    mov ax,[cmd_trace_hit_y]
    mov [cmd_block_y],ax
    call command_aim_bounds
    ret
# Distance in tenths of a 64-unit chart cell, rounded upwards. This uses
# the same reduced squared distance as the firing check, without changing AX.
command_measure_distance:
    push ax
    push bx
    push cx
    push dx
    mov bx,25
    mul bx
    mov cx,4
command_distance_scale:
    shr dx,1
    rcr ax,1
    loop command_distance_scale
    xor dx,dx
    mov bx,0x4000
command_distance_root:
    mov cx,dx
    add cx,bx
    shr dx,1
    cmp ax,cx
    jb command_distance_root_next
    sub ax,cx
    add dx,bx
command_distance_root_next:
    shr bx,1
    shr bx,1
    jnz command_distance_root
    test ax,ax
    jz command_distance_store
    inc dx
command_distance_store:
    mov [cmd_distance10],dx
    pop dx
    pop cx
    pop bx
    pop ax
    ret
cmd_aim_min_x: .byte 255
cmd_aim_max_x: .byte 0
cmd_aim_min_y: .byte 255
cmd_aim_max_y: .byte 0
command_aim_bounds:
    mov word ptr [cmd_aim_min_x],255
    mov word ptr [cmd_aim_min_y],255
    mov si,offset cmd_trace_points
    mov bp,[cmd_trace_count]
command_aim_bounds_point:
    test bp,bp
    jz command_aim_bounds_done
    lodsw
    cmp al,[cmd_aim_min_x]
    jae command_aim_bounds_right
    mov [cmd_aim_min_x],al
command_aim_bounds_right:
    cmp al,[cmd_aim_max_x]
    jbe command_aim_bounds_top
    mov [cmd_aim_max_x],al
command_aim_bounds_top:
    cmp ah,[cmd_aim_min_y]
    jae command_aim_bounds_bottom
    mov [cmd_aim_min_y],ah
command_aim_bounds_bottom:
    cmp ah,[cmd_aim_max_y]
    jbe command_aim_bounds_next
    mov [cmd_aim_max_y],ah
command_aim_bounds_next:
    dec bp
    jmp command_aim_bounds_point
command_aim_bounds_done:
    ret
command_trace:
    mov byte ptr [cmd_trace_hit],0
    cmp byte ptr [cmd_trace_record],0
    je command_trace_start
    mov word ptr [cmd_trace_count],0
command_trace_start:
    mov ax,[cmd_trace_to_x]
    sub ax,[cmd_trace_from_x]
    jns command_trace_x_abs
    neg ax
command_trace_x_abs:
    mov bx,ax
    mov ax,[cmd_trace_to_y]
    sub ax,[cmd_trace_from_y]
    jns command_trace_y_abs
    neg ax
command_trace_y_abs:
    cmp ax,bx
    jae command_trace_max
    mov ax,bx
command_trace_max:
    add ax,7
    mov cl,3
    shr ax,cl
    or ax,ax
    jnz command_trace_length
    inc ax
command_trace_length:
    mov [cmd_trace_steps],ax
    mov ax,[cmd_trace_from_x]
    shl ax,cl
    mov [cmd_trace_x],ax
    mov ax,[cmd_trace_from_y]
    shl ax,cl
    mov [cmd_trace_y],ax
    mov ax,[cmd_trace_to_x]
    sub ax,[cmd_trace_from_x]
    shl ax,cl
    cwd
    idiv word ptr [cmd_trace_steps]
    mov [cmd_trace_dx],ax
    mov ax,[cmd_trace_to_y]
    sub ax,[cmd_trace_from_y]
    shl ax,cl
    cwd
    idiv word ptr [cmd_trace_steps]
    mov [cmd_trace_dy],ax
    mov bp,[cmd_trace_steps]
command_trace_step:
    mov ax,[cmd_trace_dx]
    add [cmd_trace_x],ax
    mov ax,[cmd_trace_dy]
    add [cmd_trace_y],ax
    mov ax,[cmd_trace_x]
    mov bx,[cmd_trace_y]
    mov cl,3
    sar ax,cl
    sar bx,cl
    mov [cmd_trace_hit_x],ax
    mov [cmd_trace_hit_y],bx
    cmp byte ptr [cmd_trace_record],0
    je command_trace_tile
    push ax
    push bx
    cmp bx,0
    jl command_trace_no_chart_point
    call command_project
    mov bx,[cmd_trace_count]
    shl bx,1
    mov [cmd_trace_points+bx],cl
    mov [cmd_trace_points+bx+1],dl
    inc word ptr [cmd_trace_count]
command_trace_no_chart_point:
    pop bx
    pop ax
command_trace_tile:
    cmp byte ptr [cmd_trace_kind],1
    je command_trace_next
    call command_tile
    cmp al,25
    jae command_trace_rock
    cmp byte ptr [cmd_trace_kind],0
    jne command_trace_next
    cmp al,4
    jae command_trace_coast
command_trace_next:
    dec bp
    jnz command_trace_step
    ret
command_trace_rock:
    mov byte ptr [cmd_trace_hit],2
    ret
command_trace_coast:
    mov byte ptr [cmd_trace_hit],1
    ret

command_tick:
    inc word ptr [tick_count]
    call command_radio_tick
    call command_cinema_tick
    call command_sailing_tick
    mov ax,[tick_count]
    and al,63
    mov [cmd_radar_phase],al
    cmp byte ptr [cmd_launch_age],0
    je command_tick_fx
    dec byte ptr [cmd_launch_age]
command_tick_fx:
    mov si,offset cmd_effects
    mov cx,8
command_fx_age:
    cmp byte ptr [si],0
    je command_fx_next
    dec byte ptr [si]
command_fx_next:
    add si,8
    loop command_fx_age
    mov si,offset cmd_reload
    mov cx,3
command_reload_tick:
    cmp word ptr [si],0
    je command_reload_next
    dec word ptr [si]
command_reload_next:
    add si,2
    loop command_reload_tick
    cmp word ptr [cmd_message_life],0
    je command_tick_battle
    dec word ptr [cmd_message_life]
    jnz command_tick_battle
    cmp byte ptr [cmd_state],0
    jne command_tick_battle
    mov byte ptr [cmd_message],0
command_tick_battle:
    cmp byte ptr [cmd_state],0
    jne command_tick_radar
    call command_spawn
    call command_enemies_tick
    call command_shots_tick
command_tick_radar:
    call command_radar_tick
    ret
command_sailing_tick:
    cmp byte ptr [cmd_bb_dir],1
    jne command_wave_east
    sub word ptr [cmd_wave_phase],2
    jns command_sailing_move
    add word ptr [cmd_wave_phase],320
    jmp command_sailing_move
command_wave_east:
    add word ptr [cmd_wave_phase],2
    cmp word ptr [cmd_wave_phase],320
    jb command_sailing_move
    sub word ptr [cmd_wave_phase],320
command_sailing_move:
    inc byte ptr [cmd_move_clock]
    cmp byte ptr [cmd_move_clock],12
    jb command_sailing_done
    mov byte ptr [cmd_move_clock],0
    cmp byte ptr [cmd_bb_dir],1
    jne command_sailing_west
    inc word ptr [cmd_bb_x]
    cmp word ptr [cmd_bb_x],592
    jb command_sailing_chart
    mov byte ptr [cmd_bb_dir],3
    mov byte ptr [cmd_cinema_cached],255
    jmp command_sailing_order
command_sailing_west:
    dec word ptr [cmd_bb_x]
    cmp word ptr [cmd_bb_x],176
    ja command_sailing_chart
    mov byte ptr [cmd_bb_dir],1
    mov byte ptr [cmd_cinema_cached],255
    jmp command_sailing_order
command_sailing_chart:
command_sailing_order:
    call command_order
command_sailing_done:
    ret
command_set_message:
    mov [cmd_message],al
    mov word ptr [cmd_message_life],54
    ret

# Implemented below: orders and projectiles use the same chart geometry.
command_fire:
    cmp byte ptr [cmd_state],0
    je command_fire_running
    cmp byte ptr [cmd_state],1
    jne command_fire_restart
    inc byte ptr [cmd_level]
    cmp byte ptr [cmd_level],10
    jbe command_fire_restart
    mov byte ptr [cmd_level],1
command_fire_restart:
    call command_init
command_fire_running:
    call command_order
    mov al,1
    cmp byte ptr [cmd_in_range],0
    jne command_fire_range_ok
    cmp byte ptr [cmd_too_close],0
    je command_fire_message
    mov al,3
    jmp command_fire_message
command_fire_range_ok:
    xor bx,bx
    mov bl,[cmd_weapon]
    shl bx,1
    mov al,2
    cmp word ptr [cmd_reload+bx],0
    jne command_fire_message
command_fire_valid:
    mov byte ptr [cmd_shot_owner],0
    mov al,[cmd_weapon]
    mov [cmd_shot_kind],al
    xor bx,bx
    mov bl,al
    mov al,[cmd_damage+bx]
    mov [cmd_shot_damage],al
    mov al,[cmd_lock]
    mov [cmd_shot_target],al
    mov ax,[cmd_origin_x]
    mov bx,[cmd_origin_y]
    mov cx,[cmd_order_x]
    mov dx,[cmd_order_y]
    call command_create_shot
    cmp word ptr [cmd_created],0
    je command_fire_done
    xor bx,bx
    mov bl,[cmd_weapon]
    mov al,bl
    mov [cmd_launch_kind],al
    call command_cinema_bearing
    mov [cmd_launch_angle],al
    mov byte ptr [cmd_launch_age],32
command_fire_fx_ready:
    mov al,[cmd_launch_kind]
    add al,4
    call command_set_message
    xor bx,bx
    mov bl,[cmd_weapon]
    shl bx,1
    mov ax,[cmd_reload_period+bx]
    mov [cmd_reload+bx],ax
    inc word ptr [cmd_fire_counts+bx]
    mov al,SFX_HEAVY
    cmp byte ptr [cmd_weapon],2
    jne command_fire_sound
    mov al,SFX_ROCKET
command_fire_sound:
    call sound_event
    ret
command_fire_message:
    call command_set_message
command_fire_done:
    ret

.include "src/command-shots.inc"
.include "src/command-enemies.inc"
.include "src/command-radar.inc"
