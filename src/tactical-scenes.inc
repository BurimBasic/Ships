radio_scene0: .asciz "RADIO0.BIN"
radio_scene1: .asciz "RADIO1.BIN"
radio_scene2: .asciz "RADIO2.BIN"
radio_clean: .asciz "RADIOC.BIN"
radio_full: .asciz "RADIOF.BIN"
radar_scene0: .asciz "RADAR0.BIN"
radar_scene1: .asciz "RADAR1.BIN"
radar_scene2: .asciz "RADAR2.BIN"
radar_scene3: .asciz "RADAR3.BIN"
graze_scene: .asciz "GRAZE.BIN"
harbor_scene: .asciz "HARBOR.BIN"
tactical_scenes:
    mov byte ptr [level],10
    call level_init
    call render_frame
    call hud_static
    call hud_update
    mov dx,offset radio_scene0
    call capture_screen
    mov bp,32
    call radio_scene_step
    mov dx,offset radio_scene1
    call capture_screen
    mov bp,90
    call radio_scene_step
    mov dx,offset radio_scene2
    call capture_screen
    mov bp,90
    call radio_scene_step
    mov dx,offset radio_clean
    call capture_screen
    mov byte ptr [scene_valid],0
    call render_frame
    mov dx,offset radio_full
    call capture_screen
    mov byte ptr [level],1
    call level_init
    mov ax,400
    mov bx,240
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],160
    mov si,offset enemies
    mov ax,400
    mov bx,144
    mov dl,4
    call scene_ship
    add si,EN_SIZE
    mov ax,480
    mov bx,240
    call scene_ship
    mov byte ptr [radar_phase],16
    call scene_draw
    mov dx,offset radar_scene0
    call capture_screen
    mov byte ptr [radar_phase],63
    call radar_tick
    call scene_draw
    mov dx,offset radar_scene1
    call capture_screen
    mov bp,16
radar_scene_step:
    push bp
    call radar_tick
    pop bp
    dec bp
    jnz radar_scene_step
    call scene_draw
    mov dx,offset radar_scene2
    call capture_screen
    mov byte ptr [enemies],0
    mov byte ptr [enemies+EN_SIZE],0
    mov bp,80
radar_scene_fade:
    push bp
    call radar_tick
    pop bp
    dec bp
    jnz radar_scene_fade
    call scene_draw
    mov dx,offset radar_scene3
    call capture_screen
    mov byte ptr [player_dir],1
    mov byte ptr [player_invul],0
    mov byte ptr [shots],1
    mov byte ptr [shots+13],1
    mov word ptr [shots+2],3256
    mov word ptr [shots+4],1984
    mov word ptr [shots+6],8
    mov word ptr [shots+8],0
    mov word ptr [shots+10],40
    mov byte ptr [shots+12],2
    mov byte ptr [shots+18],20
    call shots_tick
    call scene_draw
    mov dx,offset graze_scene
    call capture_screen
    mov ax,400
    mov bx,440
    call scene_player
    mov word ptr [camera_y],320
    mov si,offset enemies
    mov ax,336
    mov bx,400
    mov dl,3
    call scene_ship
    add si,EN_SIZE
    mov ax,464
    mov dl,2
    call scene_ship
    mov word ptr [harbor_cooldown],0
    mov word ptr [harbor_cooldown+2],0
    call harbor_tick
    call scene_draw
    mov dx,offset harbor_scene
    call capture_screen
    ret
radio_scene_step:
    push bp
    call radio_tick
    call render_frame
    pop bp
    dec bp
    jnz radio_scene_step
    ret
