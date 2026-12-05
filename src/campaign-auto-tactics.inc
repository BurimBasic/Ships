auto_lock: .byte 0
auto_mode: .byte 0
auto_side: .byte 0
auto_side_ticks: .byte 120
auto_distance: .word 0
auto_escape_x: .word 400
auto_escape_y: .word 368
auto_threat_dir: .byte 0
auto_escape_dir: .byte 0
auto_evades: .word 0
auto_coast: .byte 0
auto_threat_point: .byte 0
auto_mode_names: .word auto_guard,auto_close,auto_pass,auto_evade,auto_cover
auto_guard: .asciz "GUARD"
auto_close: .asciz "CLOSE"
auto_pass: .asciz "PASS"
auto_evade: .asciz "EVADE"
auto_cover: .asciz "COVER"

# Engine drag takes about v*v/8 world pixels to stop. Check that envelope before
# allowing another acceleration toward a coast; ordinary helm physics is intact.
auto_brake_tick:
    mov byte ptr [auto_coast],0
    cmp byte ptr [autopilot],0
    je auto_brake_done
    mov ax,[player_vx]
    mov bx,ax
    test bx,bx
    jns auto_brake_x_abs
    neg bx
auto_brake_x_abs:
    imul bx
    sar ax,1
    sar ax,1
    sar ax,1
    add ax,[player_x]
    mov [check_x],ax
    mov ax,[player_vy]
    mov bx,ax
    test bx,bx
    jns auto_brake_y_abs
    neg bx
auto_brake_y_abs:
    imul bx
    sar ax,1
    sar ax,1
    sar ax,1
    add ax,[player_y]
    mov [check_y],ax
    mov word ptr [water_rx],16
    mov word ptr [water_ry],16
    call check_water
    cmp byte ptr [check_result],0
    je auto_brake_done
    # Steering may continue while the engine coasts through a delayed turn.
    mov ax,[auto_input_x]
    mov bx,[auto_input_y]
    or ax,bx
    jz auto_brake_done
    mov byte ptr [auto_coast],1
    inc word ptr [auto_brakes]
auto_brake_done:
    ret
auto_brakes: .word 0

# Predict a collision twenty ticks ahead using both observed velocities.
# No invulnerability, projectile removal, or extra speed is granted to the bot.
auto_threat_scan:
    mov byte ptr [auto_threat_point],0
    mov si,offset shots
    mov cx,SHOT_COUNT
auto_threat_next:
    cmp byte ptr [si],0
    je auto_threat_skip
    cmp byte ptr [si+13],1
    jne auto_threat_skip
    cmp byte ptr [si+1],2
    je auto_threat_ballistic
    cmp byte ptr [si+1],3
    je auto_threat_ballistic
    mov ax,[si+6]
    sub ax,[player_vx]
    mov bx,20
    imul bx
    add ax,[si+2]
    sub ax,[player_fx]
    test ax,ax
    jns auto_threat_x
    neg ax
auto_threat_x:
    cmp ax,320
    ja auto_threat_skip
    mov ax,[si+8]
    sub ax,[player_vy]
    imul bx
    add ax,[si+4]
    sub ax,[player_fy]
    test ax,ax
    jns auto_threat_y
    neg ax
auto_threat_y:
    cmp ax,320
    ja auto_threat_skip
    jmp auto_threat_found
auto_threat_ballistic:
    cmp word ptr [si+10],40
    ja auto_threat_skip
    mov ax,[si+14]
    sub ax,[player_x]
    mov bx,[si+16]
    sub bx,[player_y]
    call pilot_distance
    cmp ax,56
    ja auto_threat_skip
    mov byte ptr [auto_threat_point],1
    mov al,[player_dir]
    add al,6
    and al,7
    mov [auto_threat_dir],al
    stc
    ret
auto_threat_found:
    mov al,[si+12]
    mov [auto_threat_dir],al
    stc
    ret
auto_threat_skip:
    add si,SHOT_SIZE
    dec cx
    jz auto_threat_done
    jmp auto_threat_next
auto_threat_done:
    clc
    ret

# Prefer the perpendicular course requiring the smaller helm change.
# Probe the middle and end of a maneuver with the complete player envelope.
auto_sidestep:
    mov al,[auto_threat_dir]
    add al,2
    and al,7
    mov dl,al
    sub al,[player_dir]
    and al,7
    cmp al,2
    jbe auto_escape_first
    cmp al,6
    jae auto_escape_first
    add dl,4
    and dl,7
auto_escape_first:
    # Keep the nearest safe helm course; do not reverse a moving ship just
    # because a periodic strafe preference changed during an incoming salvo.
auto_escape_start:
    mov [auto_escape_dir],dl
    mov bp,2
auto_escape_try:
    xor bx,bx
    mov bl,[auto_escape_dir]
    shl bx,1
    mov ax,[step_x+bx]
    mov dx,[step_y+bx]
    mov cl,3
    shl ax,cl
    shl dx,cl
    add ax,[player_x]
    add dx,[player_y]
    mov [check_x],ax
    mov [check_y],dx
    mov word ptr [water_rx],12
    mov word ptr [water_ry],12
    call check_water
    cmp byte ptr [check_result],0
    jne auto_escape_other
    sub ax,[player_x]
    sub dx,[player_y]
    shl ax,1
    shl dx,1
    add ax,[player_x]
    add dx,[player_y]
    mov [check_x],ax
    mov [check_y],dx
    call check_water
    cmp byte ptr [check_result],0
    jne auto_escape_other
    # Reject a maneuver through a nearby enemy hull, including its bow.
    mov si,offset enemies
    mov cx,EN_COUNT
auto_escape_hulls:
    cmp byte ptr [si],0
    je auto_escape_hull_next
    mov ax,[check_x]
    mov bx,[check_y]
    call enemy_extents
    sub ax,[si+2]
    jns auto_escape_absx
    neg ax
auto_escape_absx:
    mov dx,[water_rx]
    add dx,18
    cmp ax,dx
    ja auto_escape_hull_next
    sub bx,[si+4]
    jns auto_escape_absy
    neg bx
auto_escape_absy:
    mov dx,[water_ry]
    add dx,18
    cmp bx,dx
    jbe auto_escape_other
auto_escape_hull_next:
    add si,EN_SIZE
    loop auto_escape_hulls
    mov ax,[check_x]
    mov [auto_escape_x],ax
    mov ax,[check_y]
    mov [auto_escape_y],ax
    stc
    ret
auto_escape_other:
    add byte ptr [auto_escape_dir],4
    and byte ptr [auto_escape_dir],7
    dec bp
    jnz auto_escape_try
    clc
    ret
