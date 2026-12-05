enemy_spawn_tick:
    mov al,[wave_total]
    cmp al,[wave_goal]
    jae spawn_done
    cmp word ptr [spawn_wait],0
    je spawn_attempt
    dec word ptr [spawn_wait]
    ret
spawn_attempt:
    mov si,offset enemies
    mov cx,EN_COUNT
    xor bx,bx
spawn_count:
    cmp byte ptr [si],0
    je spawn_count_next
    inc bx
spawn_count_next:
    add si,EN_SIZE
    loop spawn_count
    cmp bl,[active_limit]
    jae spawn_retry
    mov si,offset enemies
    xor di,di
spawn_slot:
    cmp byte ptr [si],0
    je spawn_create
    add si,EN_SIZE
    inc di
    jmp spawn_slot
spawn_create:
    xor bx,bx
    mov bl,[level]
    dec bx
    shl bx,1
    shl bx,1
    shl bx,1
    xor ax,ax
    mov al,[wave_total]
    and ax,7
    add bx,ax
    mov al,[wave_ranks+bx]
    mov [si+1],al
    xor bx,bx
    mov bl,al
    mov al,[rank_hp+bx]
    mov [si+7],al
    mov [si+22],al
    mov byte ptr [si+6],2
    mov byte ptr [si+10],0
    mov byte ptr [si+11],2
    mov byte ptr [si+12],0
    mov byte ptr [si+19],0
    mov byte ptr [si+23],0
    mov word ptr [si+20],0
    mov bx,di
    mov al,[spawn_flows+bx]
    cmp word ptr [boss_ptr],0
    je spawn_flow_ready
    cmp di,1
    jne spawn_flow_ready
    mov al,1
spawn_flow_ready:
    mov [si+18],al
    xor bx,bx
    mov bl,[tactic]
    mov ax,bx
    shl bx,1
    add bx,ax
    shl bx,1
    add bx,di
    mov al,[tactic_roles+bx]
    cmp byte ptr [level],1
    jne spawn_role
    xor al,al
spawn_role:
    mov [si+13],al
    mov bp,3
spawn_lane_try:
    inc byte ptr [spawn_lane]
    cmp byte ptr [spawn_lane],3
    jb spawn_lane_index
    mov byte ptr [spawn_lane],0
spawn_lane_index:
    xor bx,bx
    mov bl,[spawn_lane]
    mov al,[spawn_flows+bx]
    mov [si+18],al
    shl bx,1
    mov ax,[spawn_points+bx]
    mov [si+2],ax
    mov word ptr [si+4],48
    mov ax,[si+2]
    mov bx,[si+4]
    call enemy_extents
    mov [check_x],ax
    mov [check_y],bx
    call check_water
    cmp byte ptr [check_result],0
    jne spawn_lane_next
    call enemy_hull_clear
    jc spawn_lane_next
    # The complete arrival hull must lie beyond the view plus a 24px margin.
    mov dx,ax
    add dx,[water_rx]
    mov cx,[camera_x]
    sub cx,24
    cmp dx,cx
    jl spawn_view_clear
    mov dx,ax
    sub dx,[water_rx]
    add cx,304
    cmp dx,cx
    jg spawn_view_clear
    mov dx,bx
    add dx,[water_ry]
    mov cx,[camera_y]
    sub cx,24
    cmp dx,cx
    jl spawn_view_clear
    mov dx,bx
    sub dx,[water_ry]
    add cx,240
    cmp dx,cx
    jle spawn_lane_next
spawn_view_clear:
    sub ax,[player_x]
    sub bx,[player_y]
    call pilot_distance
    cmp ax,96
    jb spawn_lane_next
    call enemy_assign_route
    mov byte ptr [si],1
    cmp byte ptr [si+1],1
    jne spawn_commander_ready
    mov word ptr [tactic_timer],1
spawn_commander_ready:
    inc byte ptr [wave_total]
    mov word ptr [si+8],120
    mov word ptr [spawn_wait],90
    ret
spawn_lane_next:
    dec bp
    jnz spawn_lane_try
spawn_retry:
    mov word ptr [spawn_wait],12
spawn_done:
    ret

enemies_tick:
    cmp word ptr [contact_timer],0
    je contact_tick_done
    dec word ptr [contact_timer]
contact_tick_done:
    mov si,offset enemies
    mov cx,EN_COUNT
enemy_tick_loop:
    cmp byte ptr [si],0
    je enemy_tick_next
    push cx
    cmp byte ptr [si+13],2
    jne enemy_no_report
    test byte ptr [tick_count],7
    jnz enemy_no_report
    call scout_report
enemy_no_report:
    cmp si,[boss_ptr]
    jne enemy_regular_move
    call boss_move
    jmp enemy_shoot_update
enemy_regular_move:
    inc byte ptr [si+10]
    xor bx,bx
    mov bl,[si+1]
    mov al,[rank_period+bx]
    cmp [si+10],al
    jb enemy_shoot_update
    mov byte ptr [si+10],0
    call enemy_move
enemy_shoot_update:
    cmp word ptr [si+8],0
    je enemy_shoot_now
    dec word ptr [si+8]
    jmp enemy_tick_pop
enemy_shoot_now:
    xor bx,bx
    mov bl,[level]
    dec bx
    xor ax,ax
    mov al,[level_fire+bx]
    xor bx,bx
    mov bl,[si+1]
    xor dx,dx
    mov dl,[rank_fire_adjust+bx]
    add ax,dx
    mov [si+8],ax
    cmp byte ptr [si+1],5
    je enemy_tick_pop
    call enemy_fire
enemy_tick_pop:
    pop cx
enemy_tick_next:
    add si,EN_SIZE
    loop enemy_tick_loop
    ret

# AX/BX unchanged; collision radius follows the proposed hull orientation.
enemy_extents:
    push ax
    push bx
    push dx
    xor bx,bx
    mov bl,[si+1]
    xor ax,ax
    mov al,[rank_beam+bx]
    shr ax,1
    mov dx,ax
    shl bx,1
    mov ax,[rank_length+bx]
    shr ax,1
    test byte ptr [si+6],1
    jz enemy_extents_vertical
    xchg ax,dx
enemy_extents_vertical:
    mov [water_rx],dx
    mov [water_ry],ax
    pop dx
    pop bx
    pop ax
    ret

# Proposed center AX/BX and current SI; carry rejects overlap with any full hull.
enemy_hull_clear:
    push ax
    push bx
    push cx
    push dx
    push di
    push bp
    mov [scratch+2],ax
    mov [scratch+4],bx
    mov ax,[water_rx]
    mov [scratch+6],ax
    mov ax,[water_ry]
    mov [scratch+8],ax
    mov di,offset enemies
    mov bp,EN_COUNT
hull_scan:
    cmp di,si
    je hull_next
    cmp byte ptr [di],0
    je hull_next
    xor bx,bx
    mov bl,[di+1]
    xor ax,ax
    mov al,[rank_beam+bx]
    shr ax,1
    mov cx,ax
    shl bx,1
    mov ax,[rank_length+bx]
    shr ax,1
    test byte ptr [di+6],1
    jz hull_scan_extents
    xchg ax,cx
hull_scan_extents:
    add cx,[scratch+6]
    add cx,4
    add ax,[scratch+8]
    add ax,4
    mov dx,[scratch+2]
    sub dx,[di+2]
    jns hull_scan_xabs
    neg dx
hull_scan_xabs:
    cmp dx,cx
    jae hull_next
    mov dx,[scratch+4]
    sub dx,[di+4]
    jns hull_scan_yabs
    neg dx
hull_scan_yabs:
    cmp dx,ax
    jae hull_next
    stc
    jmp hull_scan_done
hull_next:
    add di,EN_SIZE
    dec bp
    jnz hull_scan
    clc
hull_scan_done:
    pop bp
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret

enemy_move:
    mov ax,[si+2]
    mov bx,[si+4]
    mov dl,[si+6]
    cmp byte ptr [si+19],0
    jne enemy_waypoint
    mov cx,ax
    and cx,31
    cmp cx,16
    jne enemy_keep_course
    mov cx,bx
    and cx,31
    cmp cx,16
    jne enemy_keep_course
    call enemy_flow
    cmp dl,5
    je enemy_station
    cmp dl,4
    je enemy_keep_course
    mov [scratch+10],dl
    cmp byte ptr [level],1
    je enemy_choose_course
    cmp word ptr [si+4],112
    jb enemy_choose_course
    cmp byte ptr [si+1],1
    je enemy_flagship
    cmp byte ptr [si+13],1
    je enemy_escort
    cmp byte ptr [si+13],2
    je enemy_scout
    cmp byte ptr [si+13],3
    je enemy_flank_contact
    jmp enemy_choose_course
enemy_flagship:
    # Flagships patrol the protected central channel between two firing stations.
    cmp byte ptr [si+19],0
    jne enemy_choose_course
    jmp enemy_choose_course
enemy_escort:
    cmp word ptr [tick_count],420
    jb enemy_escort_leader
    mov di,[boss_ptr]
    test di,di
    jz enemy_choose_course
    cmp byte ptr [di+1],5
    jne enemy_choose_course
    cmp word ptr [tick_count],900
    jae enemy_choose_course
enemy_escort_leader:
    call find_leader
    cmp di,0
    je enemy_choose_course
    mov ax,[di+2]
    mov bx,[di+4]
    sub bx,64
    cmp word ptr [di+4],96
    jae escort_lateral
    mov bx,[di+4]
    add bx,96
escort_lateral:
    test byte ptr [si+18],1
    jz escort_starboard
    sub ax,64
    cmp byte ptr [di+1],0
    jne escort_goal
    sub ax,112
    jmp escort_goal
escort_starboard:
    add ax,64
    cmp byte ptr [di+1],0
    jne escort_goal
    add ax,112
escort_goal:
    cmp ax,64
    jae escort_goal_high
    mov ax,64
escort_goal_high:
    cmp ax,704
    jbe escort_goal_ready
    mov ax,704
escort_goal_ready:
    mov [target_x],ax
    mov [target_y],bx
    jmp enemy_dynamic_goal
enemy_scout:
    # Scouts report contacts while still advancing on the harbor objective.
    jmp enemy_choose_course
enemy_flank_contact:
    jmp enemy_choose_course
enemy_dynamic_goal:
    mov ax,[si+2]
    mov bx,[si+4]
    call enemy_goal_direction
    # Probe the whole next cell before abandoning the static clearance route.
    push ax
    push bx
    push dx
    mov cl,5
    mov dx,1
    shl dx,cl
    mov al,[aim_dir]
    shr al,1
    mov dl,al
    mov ax,[si+2]
    mov bx,[si+4]
    call probe_next_cell
    pop dx
    pop bx
    pop ax
    cmp byte ptr [check_result],0
    jne enemy_choose_course
    mov dl,[aim_dir]
    shr dl,1
    mov [scratch+10],dl
enemy_choose_course:
    mov ax,[si+2]
    mov bx,[si+4]
    mov dl,[scratch+10]
    jmp enemy_turn
enemy_station:
    test byte ptr [si+18],3
    jz enemy_attack_station
    # Outer columns converge only after their distinct flank approach.
    mov byte ptr [si+18],0
    ret
enemy_attack_station:
    inc word ptr [si+20]
    cmp word ptr [si+20],18
    jb enemy_move_done
    mov word ptr [si+20],0
    mov ax,[si+2]
    add ax,64
    test byte ptr [si+13],1
    jz enemy_station_x
    sub ax,128
enemy_station_x:
    mov [si+14],ax
    mov ax,[si+4]
    mov [si+16],ax
    mov byte ptr [si+19],1
    ret
enemy_waypoint:
    cmp ax,[si+14]
    jne enemy_waypoint_aim
    cmp bx,[si+16]
    jne enemy_waypoint_aim
    cmp byte ptr [si+19],2
    jne enemy_waypoint_end
    and ax,0xffe0
    add ax,16
    and bx,0xffe0
    add bx,16
    mov [si+14],ax
    mov [si+16],bx
    mov byte ptr [si+19],3
    ret
enemy_waypoint_end:
    mov byte ptr [si+19],0
    ret
enemy_waypoint_aim:
    mov ax,[si+14]
    mov [target_x],ax
    mov ax,[si+16]
    mov [target_y],ax
    mov ax,[si+2]
    mov bx,[si+4]
    call enemy_goal_direction
    mov dl,[aim_dir]
    shr dl,1
    jmp enemy_turn
enemy_keep_course:
    mov dl,[si+6]
enemy_turn:
    cmp dl,[si+6]
    je enemy_move_step
    cmp dl,[si+11]
    je enemy_turn_pending
    mov [si+11],dl
    xor di,di
    mov al,[si+1]
    xor ah,ah
    mov di,ax
    mov al,[rank_turn+di]
    mov [si+12],al
enemy_turn_pending:
    cmp byte ptr [si+12],0
    je enemy_turn_complete
    dec byte ptr [si+12]
    ret
enemy_turn_complete:
    mov al,[si+6]
    mov [scratch+12],al
    mov [si+6],dl
    mov ax,[si+2]
    mov bx,[si+4]
    call enemy_extents
    mov [check_x],ax
    mov [check_y],bx
    call check_water
    cmp byte ptr [check_result],0
    jne enemy_turn_reject
    call enemy_hull_clear
    jnc enemy_move_step
enemy_turn_reject:
    mov al,[scratch+12]
    mov [si+6],al
    jmp enemy_blocked
enemy_move_step:
    cmp dl,0
    jne enemy_step_east
    dec bx
    jmp enemy_probe
enemy_step_east:
    cmp dl,1
    jne enemy_step_south
    inc ax
    jmp enemy_probe
enemy_step_south:
    cmp dl,2
    jne enemy_step_west
    inc bx
    jmp enemy_probe
enemy_step_west:
    dec ax
enemy_probe:
    call enemy_extents
    mov [check_x],ax
    mov [check_y],bx
    call check_water
    cmp byte ptr [check_result],0
    jne enemy_blocked
    call enemy_hull_clear
    jc enemy_blocked
    mov [si+2],ax
    mov [si+4],bx
    mov word ptr [si+20],0
    test byte ptr [tick_count],7
    jnz enemy_move_done
    push ax
    push bx
    xor di,di
    mov dl,[si+1]
    xor dh,dh
    mov di,dx
    xor dx,dx
    shl di,1
    mov dx,[rank_length+di]
    shr dx,1
    add dx,4
    cmp byte ptr [si+6],0
    jne enemy_wake_east
    add bx,dx
    jmp enemy_wake_emit
enemy_wake_east:
    cmp byte ptr [si+6],1
    jne enemy_wake_south
    sub ax,dx
    jmp enemy_wake_emit
enemy_wake_south:
    cmp byte ptr [si+6],2
    jne enemy_wake_west
    sub bx,dx
    jmp enemy_wake_emit
enemy_wake_west:
    add ax,dx
enemy_wake_emit:
    mov byte ptr [fx_kind],3
    mov byte ptr [fx_life],18
    call effect_add
    pop bx
    pop ax
enemy_move_done:
    ret
enemy_blocked:
    inc word ptr [si+20]
    cmp word ptr [si+20],24
    jb enemy_move_done
    mov word ptr [si+20],0
    mov dl,[si+6]
    inc dl
    and dl,3
    mov [scratch+14],dl
    mov bp,3
enemy_yield_try:
    mov ax,[si+2]
    mov bx,[si+4]
    mov dl,[scratch+14]
    call enemy_turn_clearance
    jc enemy_yield_other
    call probe_next_cell
    cmp byte ptr [check_result],0
    jne enemy_yield_other
    mov ax,[check_x]
    mov bx,[check_y]
    call enemy_hull_clear
    jc enemy_yield_other
    mov [si+14],ax
    mov [si+16],bx
    mov byte ptr [si+19],2
    ret
enemy_yield_other:
    add byte ptr [scratch+14],1
    and byte ptr [scratch+14],3
    dec bp
    jnz enemy_yield_try
    ret

# Precomputed 24x16 flow map for the complete large-ship envelope.
enemy_flow:
    push ax
    push bx
    push cx
    push di
    mov ax,[si+4]
    mov cl,5
    shr ax,cl
    mov bx,ax
    shl ax,1
    add bx,ax
    shl bx,1
    shl bx,1
    shl bx,1
    mov ax,[si+2]
    shr ax,cl
    add bx,ax
    xor ax,ax
    mov al,[map_variant]
    shl ax,1
    shl ax,1
    xor cx,cx
    mov cl,[si+18]
    and cx,3
    add ax,cx
    shl ax,1
    mov di,ax
    mov di,[flow_map_ptrs+di]
    call flow_lookup
    mov dl,al
    pop di
    pop cx
    pop bx
    pop ax
    ret

# Read one 4-bit navigation cell. MOV preserves the parity carry from SHR.
flow_lookup:
    push bx
    shr bx,1
    mov al,[di+bx]
    jc flow_lookup_low
    shr al,1
    shr al,1
    shr al,1
    shr al,1
flow_lookup_low:
    and al,15
    pop bx
    ret

find_leader:
    mov di,offset enemies
    mov cx,EN_COUNT
leader_scan:
    cmp di,si
    je leader_next
    cmp byte ptr [di],0
    je leader_next
    cmp byte ptr [di+1],1
    jbe leader_found
    cmp byte ptr [di+1],5
    je leader_found
leader_next:
    add di,EN_SIZE
    loop leader_scan
    xor di,di
leader_found:
    ret

enemy_goal_direction:
    # Choose the dominant axis, retaining a cardinal course for heavy hulls.
    push ax
    push bx
    push cx
    push dx
    mov cx,[target_x]
    sub cx,ax
    mov dx,[target_y]
    sub dx,bx
    mov ax,cx
    test ax,ax
    jns goal_abs_x
    neg ax
goal_abs_x:
    mov bx,dx
    test bx,bx
    jns goal_abs_y
    neg bx
goal_abs_y:
    cmp ax,bx
    jbe goal_vertical
    mov byte ptr [aim_dir],2
    test cx,cx
    jns goal_done
    mov byte ptr [aim_dir],6
    jmp goal_done
goal_vertical:
    mov byte ptr [aim_dir],4
    test dx,dx
    jns goal_done
    mov byte ptr [aim_dir],0
goal_done:
    pop dx
    pop cx
    pop bx
    pop ax
    ret

probe_next_cell:
    cmp dl,0
    jne probe_east
    sub bx,32
    jmp probe_cell
probe_east:
    cmp dl,1
    jne probe_south
    add ax,32
    jmp probe_cell
probe_south:
    cmp dl,2
    jne probe_west
    add bx,32
    jmp probe_cell
probe_west:
    sub ax,32
probe_cell:
    mov [check_x],ax
    mov [check_y],bx
    push ax
    mov ah,[si+6]
    mov [si+6],dl
    push ax
    call enemy_extents
    pop ax
    mov [si+6],ah
    pop ax
    call check_water
    ret

enemy_turn_clearance:
    push ax
    push dx
    mov dh,[si+6]
    mov [si+6],dl
    call enemy_extents
    mov [check_x],ax
    mov [check_y],bx
    call check_water
    cmp byte ptr [check_result],0
    jne enemy_clearance_blocked
    call enemy_hull_clear
    jmp enemy_clearance_restore
enemy_clearance_blocked:
    stc
enemy_clearance_restore:
    mov [si+6],dh
    pop dx
    pop ax
    ret

boss_move:
    inc byte ptr [si+10]
    xor bx,bx
    mov bl,[si+1]
    mov al,[rank_period+bx]
    cmp [si+10],al
    jb boss_move_done
    mov byte ptr [si+10],0
    cmp byte ptr [si+1],5
    jne dreadnought_patrol
    mov al,[si+7]
    cmp al,[si+22]
    je boss_move_done
    cmp word ptr [si+2],624
    jae boss_move_done
    mov dl,1
    jmp boss_step
dreadnought_patrol:
    mov dl,[si+6]
    cmp word ptr [si+2],592
    jb dreadnought_left_edge
    mov dl,3
dreadnought_left_edge:
    cmp word ptr [si+2],176
    ja dreadnought_turn
    mov dl,1
dreadnought_turn:
    cmp dl,[si+6]
    je boss_step
    inc byte ptr [si+12]
    cmp byte ptr [si+12],18
    jb boss_move_done
    mov byte ptr [si+12],0
    mov [si+6],dl
boss_step:
    mov ax,[si+2]
    mov bx,[si+4]
    jmp enemy_move_step
boss_move_done:
    ret

tactics_tick:
    cmp byte ptr [level],1
    je tactics_done
    dec word ptr [tactic_timer]
    jnz tactics_done
    mov word ptr [tactic_timer],1200
    # Select a group plan from contacts and the condition of the protected leader.
    mov al,1
    cmp word ptr [contact_timer],0
    je tactics_scan_leader
    mov al,3
    cmp byte ptr [level],4
    jb tactics_scan_leader
    mov al,2
tactics_scan_leader:
    mov si,offset enemies
    mov cx,EN_COUNT
tactics_leader_loop:
    cmp byte ptr [si],0
    je tactics_leader_next
    cmp byte ptr [si+1],1
    jbe tactics_leader_found
    cmp byte ptr [si+1],5
    je tactics_leader_found
tactics_leader_next:
    add si,EN_SIZE
    loop tactics_leader_loop
    jmp tactics_chosen
tactics_leader_found:
    xor al,al
    mov ah,[si+22]
    shr ah,1
    cmp [si+7],ah
    ja tactics_chosen
    mov al,3
tactics_chosen:
    cmp al,[tactic]
    je tactics_done
    mov [tactic],al
    mov al,[tactic]
    add al,2
    call voice_request
    mov si,offset enemies
    mov cx,EN_COUNT
    xor bx,bx
tactics_assign:
    push bx
    xor ax,ax
    mov al,[tactic]
    mov di,ax
    shl ax,1
    add di,ax
    shl di,1
    add di,bx
    mov al,[tactic_roles+di]
    mov [si+13],al
    cmp word ptr [si+4],288
    jae tactics_route_kept
    push bx
    push cx
    call enemy_assign_route
    pop cx
    pop bx
tactics_route_kept:
    pop bx
    inc bx
    add si,EN_SIZE
    loop tactics_assign
tactics_done:
    ret

enemy_assign_route:
    cmp byte ptr [si+13],0
    jne enemy_route_scout
    mov byte ptr [si+18],0
    ret
enemy_route_scout:
    cmp byte ptr [si+13],2
    jne enemy_route_flank
    mov byte ptr [si+18],3
    ret
enemy_route_flank:
    cmp byte ptr [si+13],3
    jne enemy_route_done
    mov byte ptr [si+18],1
    cmp word ptr [si+2],400
    jb enemy_route_done
    mov byte ptr [si+18],2
enemy_route_done:
    ret

# Scouts share a recent contact; attack ships use it for separate flank approaches.
scout_report:
    push ax
    push bx
    mov ax,[player_x]
    sub ax,[si+2]
    jns scout_report_xabs
    neg ax
scout_report_xabs:
    mov bx,[player_y]
    sub bx,[si+4]
    jns scout_report_yabs
    neg bx
scout_report_yabs:
    add ax,bx
    cmp ax,320
    ja scout_report_done
    cmp word ptr [contact_timer],0
    jne scout_contact_ready
    cmp byte ptr [tactic],1
    jne scout_contact_ready
    mov word ptr [tactic_timer],1
scout_contact_ready:
    mov ax,[player_x]
    mov [contact_x],ax
    mov ax,[player_y]
    mov [contact_y],ax
    mov word ptr [contact_timer],220
scout_report_done:
    pop bx
    pop ax
    ret
