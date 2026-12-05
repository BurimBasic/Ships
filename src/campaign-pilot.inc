pilot_controls:
    cmp byte ptr [key_state+0x0f],0
    je pilot_tab_up
    cmp byte ptr [tab_latch],0
    jne pilot_levels
    mov byte ptr [tab_latch],1
    xor byte ptr [autopilot],1
    mov byte ptr [auto_replan],0
    call hud_update
    jmp pilot_levels
pilot_tab_up:
    mov byte ptr [tab_latch],0
pilot_levels:
    mov bx,0x3b
pilot_level_scan:
    cmp byte ptr [key_state+bx],0
    jne pilot_level_key
    inc bx
    cmp bx,0x45
    jb pilot_level_scan
    mov byte ptr [level_latch],0
    ret
pilot_level_key:
    cmp bl,[level_latch]
    je pilot_controls_done
    mov [level_latch],bl
    sub bl,0x3a
    mov [level],bl
    mov byte ptr [lives],3
    mov byte ptr [rocket_charge],0
    call voice_stop
    call level_init
    call hud_static
    call hud_update
pilot_controls_done:
    ret

autopilot_end_tick:
    cmp byte ptr [autopilot],0
    je autopilot_end_done
    inc word ptr [auto_end_wait]
    cmp word ptr [auto_end_wait],90
    jb autopilot_end_done
    cmp byte ptr [screen_state],2
    jne autopilot_restart
    cmp byte ptr [level],10
    jae autopilot_restart
    inc byte ptr [level]
    jmp autopilot_new_level
autopilot_restart:
    cmp byte ptr [screen_state],1
    je autopilot_retry
    mov byte ptr [level],1
autopilot_retry:
    mov byte ptr [lives],3
autopilot_new_level:
    call level_init
    call hud_static
    call hud_update
autopilot_end_done:
    ret

# Approximate distance AX=|dx|+|dy|/2 with largest component first.
pilot_distance:
    test ax,ax
    jns pilot_abs_x
    neg ax
pilot_abs_x:
    test bx,bx
    jns pilot_abs_y
    neg bx
pilot_abs_y:
    cmp ax,bx
    jae pilot_distance_sum
    xchg ax,bx
pilot_distance_sum:
    shr bx,1
    add ax,bx
    ret

autopilot_tick:
    mov byte ptr [auto_fire],0
    mov word ptr [auto_input_x],0
    mov word ptr [auto_input_y],0
    cmp byte ptr [autopilot],0
    je autopilot_done
    cmp word ptr [turret_target],0
    je auto_navigation
    mov al,[turret_dir]
    cmp al,[turret_goal]
    jne auto_navigation
    mov byte ptr [auto_fire],1
auto_navigation:
    cmp byte ptr [auto_lock],0
    je auto_check_threat
    dec byte ptr [auto_lock]
    jmp auto_navigation_clock
auto_check_threat:
    test byte ptr [tick_count],7
    jnz auto_navigation_clock
    call auto_threat_scan
    jnc auto_navigation_clock
    call auto_sidestep
    jnc auto_navigation_clock
    mov byte ptr [auto_lock],36
    mov byte ptr [auto_mode],3
    inc word ptr [auto_evades]
    mov byte ptr [auto_replan],0
auto_navigation_clock:
    cmp byte ptr [auto_side_ticks],0
    jne auto_side_age
    xor byte ptr [auto_side],1
    mov byte ptr [auto_side_ticks],120
auto_side_age:
    dec byte ptr [auto_side_ticks]
    cmp byte ptr [auto_replan],0
    je auto_plan
    dec byte ptr [auto_replan]
    jmp auto_steer
auto_plan:
    mov byte ptr [auto_replan],16
    cmp byte ptr [auto_lock],0
    jne auto_locked_goal
    mov word ptr [auto_target],0
    mov word ptr [auto_distance],0xffff
    mov si,offset enemies
    mov cx,EN_COUNT
auto_choose:
    cmp byte ptr [si],0
    je auto_choose_next
    mov ax,[si+2]
    sub ax,[player_x]
    mov bx,[si+4]
    sub bx,[player_y]
    call pilot_distance
    cmp si,[boss_ptr]
    jne auto_regular_priority
    mov dl,[wave_total]
    cmp dl,[wave_goal]
    jae auto_regular_priority
    add ax,224
auto_regular_priority:
    cmp ax,[auto_distance]
    jae auto_choose_next
    mov [auto_distance],ax
    mov [auto_target],si
auto_choose_next:
    add si,EN_SIZE
    loop auto_choose
    mov ax,400
    mov bx,368
    mov si,[auto_target]
    test si,si
    jz auto_plan_goal
    cmp byte ptr [level],10
    jne auto_engagement
    mov dl,[wave_total]
    cmp dl,[wave_goal]
    jae auto_engagement
    cmp si,[boss_ptr]
    je auto_guard_cover
    cmp word ptr [si+4],224
    jae auto_engagement
auto_guard_cover:
    mov byte ptr [auto_mode],4
    mov ax,176
    mov bx,400
    cmp word ptr [player_x],528
    jb auto_plan_goal
    mov ax,656
    mov bx,432
    jmp auto_plan_goal
auto_engagement:
    mov ax,[si+2]
    sub ax,[player_x]
    mov bx,[si+4]
    sub bx,[player_y]
    call pilot_distance
    cmp ax,264
    ja auto_intercept
    mov ax,[player_x]
    mov [target_x],ax
    mov ax,[player_y]
    mov [target_y],ax
    mov ax,[si+2]
    mov bx,[si+4]
    call aim_at
    mov al,[aim_dir]
    mov [auto_threat_dir],al
    mov byte ptr [auto_threat_point],0
    call auto_sidestep
    jnc auto_intercept
    mov byte ptr [auto_mode],2
    jmp auto_locked_goal
auto_intercept:
    mov byte ptr [auto_mode],1
    mov si,[auto_target]
    mov ax,[si+2]
    mov bx,[si+4]
    add bx,208
    cmp bx,432
    jbe auto_plan_goal
    mov bx,432
auto_plan_goal:
    call auto_path
    jmp auto_steer
auto_locked_goal:
    mov ax,[auto_escape_x]
    mov bx,[auto_escape_y]
    call auto_path
auto_steer:
auto_follow_path:
    mov ax,[auto_way_x]
    sub ax,[player_x]
    cmp ax,5
    jg auto_right
    cmp ax,-5
    jl auto_left
    jmp auto_y
auto_right:
    mov word ptr [auto_input_x],1
    jmp auto_y
auto_left:
    mov word ptr [auto_input_x],-1
auto_y:
    mov ax,[auto_way_y]
    sub ax,[player_y]
    cmp ax,5
    jg auto_down
    cmp ax,-5
    jl auto_up
    cmp word ptr [auto_input_x],0
    jne autopilot_done
    mov byte ptr [auto_replan],0
    ret
auto_down:
    mov word ptr [auto_input_y],1
    ret
auto_up:
    mov word ptr [auto_input_y],-1
autopilot_done:
    ret

# A bounded BFS over existing 24px-clear navigation cells, rebuilt every 24 ticks.
# AX/BX goal. The full hull remains governed by normal player physics.
auto_cell:
    mov cl,5
    shr ax,cl
    shr bx,cl
    mov dx,bx
    shl bx,1
    add bx,dx
    mov cl,3
    shl bx,cl
    add ax,bx
    ret
auto_path:
    push ax
    push bx
    xor bx,bx
    mov bl,[map_variant]
    shl bx,1
    mov ax,[nav_edge_ptrs+bx]
    mov [auto_edges_ptr],ax
    pop bx
    pop ax
    call auto_cell
    mov [auto_goal],ax
    mov ax,[player_x]
    mov bx,[player_y]
    call auto_cell
    mov [auto_start],ax
    mov dx,[player_x]
    mov [auto_way_x],dx
    mov dx,[player_y]
    mov [auto_way_y],dx
    push ds
    pop es
    mov di,offset auto_parent
    mov cx,192
    mov ax,0xffff
    rep stosw
    xor bx,bx
    mov bl,[map_variant]
    shl bx,1
    shl bx,1
    shl bx,1
    mov ax,[flow_map_ptrs+bx]
    mov [auto_flow],ax
    mov di,ax
    mov bx,[auto_goal]
    call flow_lookup
    cmp al,4
    jne auto_goal_clear
    # Search a nearby clear station when the desired standoff point is land.
    mov dx,0xffff
    mov si,384
    xor bx,bx
auto_clear_station:
    call flow_lookup
    cmp al,4
    je auto_station_next
    mov ax,bx
    sub ax,[auto_goal]
    jns auto_station_abs
    neg ax
auto_station_abs:
    cmp ax,dx
    jae auto_station_next
    mov dx,ax
    mov si,bx
auto_station_next:
    inc bx
    cmp bx,384
    jb auto_clear_station
    cmp si,384
    jae auto_path_done
    mov [auto_goal],si
auto_goal_clear:
    mov ax,[auto_start]
    mov [auto_queue],ax
    mov bx,ax
    mov byte ptr [auto_parent+bx],0xfe
    mov word ptr [auto_head],0
    mov word ptr [auto_tail],2
auto_bfs_node:
    mov bx,[auto_head]
    cmp bx,[auto_tail]
    jae auto_path_done
    mov ax,[auto_queue+bx]
    add word ptr [auto_head],2
    mov [auto_node],ax
    cmp ax,[auto_goal]
    je auto_trace_path
    mov bx,ax
    mov di,[auto_edges_ptr]
    mov al,[di+bx]
    mov [auto_edges],al
    xor si,si
auto_bfs_neighbor:
    shr byte ptr [auto_edges],1
    jnc auto_bfs_next
    mov bx,[auto_node]
    add bx,[auto_dy+si]
    add bx,[auto_dx+si]
    cmp bx,384
    jae auto_bfs_next
    cmp byte ptr [auto_parent+bx],0xff
    jne auto_bfs_next
    mov ax,si
    shr ax,1
    xor al,2
    mov [auto_parent+bx],al
    mov di,[auto_tail]
    mov [auto_queue+di],bx
    add word ptr [auto_tail],2
auto_bfs_next:
    add si,2
    cmp si,8
    jb auto_bfs_neighbor
    jmp auto_bfs_node
auto_trace_path:
    mov bx,[auto_goal]
    cmp bx,[auto_start]
    je auto_path_done
    mov cx,384
auto_trace_step:
    mov di,bx
    xor ax,ax
    mov al,[auto_parent+bx]
    cmp al,3
    ja auto_path_done
    mov si,ax
    shl si,1
    add bx,[auto_dy+si]
    add bx,[auto_dx+si]
    cmp bx,[auto_start]
    je auto_waypoint
    loop auto_trace_step
    ret
auto_waypoint:
    mov ax,di
    xor dx,dx
    mov bx,24
    div bx
    mov cl,5
    shl ax,cl
    shl dx,cl
    add ax,16
    add dx,16
    mov [auto_way_x],dx
    mov [auto_way_y],ax
auto_path_done:
    ret
auto_edges_ptr: .word 0
auto_edges: .byte 0

.include "src/campaign-turret.inc"
.include "src/campaign-auto-tactics.inc"
.include "src/helm-data.inc"
