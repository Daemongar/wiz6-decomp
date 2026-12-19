; video.inc: Start and end of the graphics: choose the mode, load the driver (EGA.DRV...), get the
; memory for fonts and buffers, and look for a mouse.
herc_mode	db	0		; BIOS mode byte before
old_mode	db	0
old_equip	db	0		; BIOS equipment byte before
is_ega	db	0
is_herc	db	0
is_tandy	db	0
has_mouse	db	0
	dw	0,0

; Memory blocks: size in paragraphs, segment. The sizes of the fonts depend on the mode.
; The driver gets a copy of this table.
blk_pieces	dw	2000h,0		; 128 KB for MAZEDATA, the pictures of the maze view
blk_page	dw	800h,0		; 32 KB: hidden page
blk_cells	dw	69,0		; which window covers each of 40 x 25 characters
blk_font0	dw	40h,0
blk_font1	dw	100h,0
blk_font2	dw	100h,0
blk_font3	dw	100h,0
blk_font4	dw	100h,0
blk_slots	dw	1c00h,0		; 112 KB for the other pictures, in ten slots
blk_load	dw	140h,0		; for unpacking: tree, then 4 KB of the file
blk_tree	dw	40h,0		; MISC.HDR
blk_driver	dw	240h,0
blk_end	dw	0,0

; Routines in the driver: offset, segment. They are far calls; the driver finds the
; parameters of the caller through bp.
drv_putc	dw	103h,0		; character of the plain font in a color
drv_putf	dw	107h,0		; character of a colored font
drv_uncover	dw	10bh,0		; background of a character cell
drv_mshow	dw	10fh,0
drv_mhide	dw	113h,0
drv_mpoll	dw	117h,0
drv_begin	dw	11bh,0		; before drawing on the screen: hide the mouse
drv_end	dw	11fh,0
drv_page	dw	123h,0		; copy a character cell from the hidden page
drv_unpack	dw	127h,0
drv_frames	dw	12bh,0
drv_screen	dw	12fh,0
drv_pieces	dw	133h,0
drv_fill	dw	137h,0
drv_show	dw	13bh,0
drv_piece	dw	13fh,0
drv_flush	dw	143h,0		; forget mouse clicks
drv_blocks	dw	147h		; where the driver wants its copy of the block table
	dw	0
win_list	dw	33 dup (0)	; open windows, highest layer first, then 0

; int video_init(mode): 1 EGA, 2 CGA, 4 Hercules, 8 Tandy, 0 = leave the screen alone.
; Returns the mode, or 0 if the card isn't there, plus 1000h for a mouse. The routines
; below use its frame: [bp-2] result, [bp-4] name of the driver.
video_init_:
	push	bp
	mov	bp,sp
	sub	sp,4
	push	ds
	push	es
	push	si
	push	di
	call	seed_clock
	call	time_loops
	call	set_mode
	call	get_memory
	call	find_mouse
	call	load_driver
	mov	ax,word ptr [bp-2]
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; video_done(): back to text mode, and free the memory.
video_done_:
	push	bp
	mov	bp,sp
	sub	sp,2
	push	ds
	push	es
	push	si
	push	di
	call	text_mode
	call	free_memory
	mov	bx,offset sound_tab
	call	free_sounds
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

text_mode:
	cmp	byte ptr cs:is_herc,0
	jne	text_herc
	push	es
	sub	ax,ax
	mov	es,ax
	mov	dl,byte ptr cs:old_equip
	mov	byte ptr es:[410h],dl
	pop	es
	mov	al,byte ptr cs:old_mode
	xor	ah,ah
	int	10h
	ret
text_herc:
	call	herc_off
	mov	ah,2
	mov	bh,0
	mov	dx,0
	int	10h
	ret

herc_gfx	db	35h,2dh,2eh,7,5bh,2,57h,57h,2,3,0,0		; registers of the Hercules card: graphics
herc_txt	db	61h,50h,52h,0fh,19h,6,19h,19h,2,0dh,0bh,0ch		; and text

; Hercules card to graphics and back.
herc_on:
	push	es
	push	ds
	push	si
	push	di
	mov	ax,cs
	mov	ds,ax
	mov	al,1			; allow graphics, first page only
	mov	dx,3bfh
	out	dx,al
	mov	al,2
	lea	si,herc_gfx
	mov	bx,0
	mov	cx,4000h
	call	herc_set
	mov	ax,0
	mov	es,ax
	mov	bx,449h
	mov	al,byte ptr es:[bx]
	mov	byte ptr cs:herc_mode,al
	mov	byte ptr es:[bx],6
	pop	di
	pop	si
	pop	ds
	pop	es
	ret

herc_off:
	push	es
	push	ds
	push	si
	push	di
	mov	ax,cs
	mov	ds,ax
	mov	al,20h
	lea	si,herc_txt
	mov	bx,720h
	mov	cx,7d0h
	call	herc_set
	mov	ax,0
	mov	es,ax
	mov	bx,449h
	mov	al,byte ptr cs:herc_mode
	mov	byte ptr es:[bx],al
	pop	di
	pop	si
	pop	ds
	pop	es
	ret

; Set the mode al, the 12 registers at si, and fill cx words of the screen with bx.
herc_set:
	push	ds
	push	es
	push	ax
	push	bx
	push	cx
	mov	dx,3b8h
	out	dx,al
	mov	ax,ds
	mov	es,ax
	mov	dx,3b4h
	mov	cx,12
	xor	ah,ah
herc_set_1:
	mov	al,ah
	out	dx,al
	inc	dx
	nop
	nop
	nop
	lodsb
	out	dx,al
	nop
	nop
	nop
	inc	ah
	dec	dx
	loop	herc_set_1
	pop	cx
	mov	ax,0b000h
	cld
	mov	es,ax
	xor	di,di
	pop	ax
	rep	stosw
	mov	dx,3b8h
	pop	ax
	add	al,8
	out	dx,al
	pop	es
	pop	ds
	ret

seeds	dw	3000,1,29999		; of the random numbers

; One of the three seeds comes from the clock.
seed_clock:
	push	es
	mov	ax,0
	mov	es,ax
	mov	bx,46ch
	mov	ax,word ptr es:[bx]
	pop	es
	add	ax,2
	mov	word ptr cs:seeds+2,ax
	ret

; Switch to the graphics mode in [bp+4], if the card can do it.
set_mode:
	mov	ah,0fh
	int	10h
	mov	byte ptr cs:old_mode,al
	mov	ax,word ptr [bp+4]
	and	ax,1
	jne	try_ega
	mov	ax,word ptr [bp+4]
	and	ax,2
	jne	set_cga
	mov	ax,word ptr [bp+4]
	and	ax,4
	je	try_tandy
	jmp	try_herc
try_tandy:
	mov	ax,word ptr [bp+4]
	and	ax,8
	je	no_card
	jmp	set_tandy
try_ega:
	mov	ax,0
	push	ds
	mov	ds,ax
	mov	bx,487h			; EGA information byte
	mov	al,byte ptr [bx]
	pop	ds
	or	al,al
	je	no_card
	jmp	set_ega
no_card:
	mov	word ptr [bp-2],0
	ret
set_cga:
	cmp	byte ptr cs:old_mode,7
	jne	cga_ok
	mov	dx,3d4h
	mov	al,0fh
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al
	mov	al,64h			; a register that keeps its value: this is a color card
	out	dx,al
	nop
	nop
	nop
	in	al,dx
	cmp	al,64h
	jne	cga_none
	xchg	ah,al
	out	dx,al
cga_ok:
	mov	byte ptr cs:is_herc,0
	mov	byte ptr cs:is_ega,0
	mov	byte ptr cs:is_tandy,0
	push	es
	sub	ax,ax
	mov	es,ax
	mov	dl,byte ptr es:[410h]
	mov	byte ptr cs:old_equip,dl
	and	dl,0cfh
	or	dl,10h			; equipment: 40 columns, color
	mov	byte ptr es:[410h],dl
	mov	ax,4			; mode 4: 320 x 200, 4 colors
	int	10h
	pop	es
	mov	ah,0bh
	mov	bx,101h
	int	10h
	mov	word ptr [bp-2],2
	mov	bx,offset cga_drv
	mov	word ptr [bp-4],bx
	ret
cga_none:
	mov	word ptr [bp-2],0
	ret
try_herc:
	mov	dx,3bah
	in	al,dx			; does the vertical sync bit ever change?
	and	al,80h
	xchg	ah,al
	mov	cx,1388h
herc_sync:
	in	al,dx
	and	al,80h
	cmp	al,ah
	jne	herc_ok
	loop	herc_sync
	mov	word ptr [bp-2],0
	ret
herc_ok:
	mov	byte ptr cs:is_herc,1
	mov	byte ptr cs:is_ega,0
	mov	byte ptr cs:is_tandy,0
	call	herc_on
	mov	word ptr [bp-2],4
	mov	bx,offset herc_drv
	mov	word ptr [bp-4],bx
	ret

ega_colors	db	0,17h,11h,15h,14h,16h,12h,13h,10h,7,1,5,4,6,2,3		; palette registers and border
	db	0
tandy_colors	db	0,0fh,9,0dh,0ch,0eh,0ah,0bh,8,7,1,5,4,6,2,3
	db	0
set_ega:
	mov	byte ptr cs:is_herc,0
	mov	byte ptr cs:is_tandy,0
	mov	byte ptr cs:is_ega,1
	push	es
	sub	ax,ax
	mov	es,ax
	mov	dl,byte ptr es:[410h]
	mov	byte ptr cs:old_equip,dl
	and	dl,0cfh
	mov	byte ptr es:[410h],dl
	pop	es
	mov	ax,0dh			; mode 0dh: 320 x 200, 16 colors
	int	10h
	mov	ax,cs
	mov	es,ax
	mov	dx,offset ega_colors
	mov	ax,1002h
	int	10h
	mov	word ptr [bp-2],1
	mov	bx,offset ega_drv
	mov	word ptr [bp-4],bx
	ret
set_tandy:
	cmp	byte ptr cs:old_mode,7
	jne	tandy_ok
	mov	dx,3d4h
	mov	al,0fh
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al
	mov	al,64h
	out	dx,al
	nop
	nop
	nop
	in	al,dx
	cmp	al,64h
	jne	tandy_none
	xchg	ah,al
	out	dx,al
tandy_ok:
	mov	byte ptr cs:is_herc,0
	mov	byte ptr cs:is_ega,0
	mov	byte ptr cs:is_tandy,1
	push	es
	sub	ax,ax
	mov	es,ax
	mov	dl,byte ptr es:[410h]
	mov	byte ptr cs:old_equip,dl
	and	dl,0cfh
	or	dl,10h
	mov	byte ptr es:[410h],dl
	mov	ax,9			; mode 9: 320 x 200, 16 colors
	int	10h
	pop	es
	mov	ax,cs
	mov	es,ax
	mov	dx,offset tandy_colors
	mov	ax,1002h
	int	10h
	mov	word ptr [bp-2],8
	mov	bx,offset tandy_drv
	mov	word ptr [bp-4],bx
	ret
tandy_none:
	mov	word ptr [bp-2],0
	ret

ega_drv	db	'ega.drv',0
cga_drv	db	'cga.drv',0
herc_drv	db	'herc.drv',0
tandy_drv	db	'tandy.drv',0
drv_handle	dw	0

; Read the driver, fill in its segment in the table, and give it the block table.
load_driver:
	push	ds
	push	es
	mov	ah,3dh
	mov	al,0
	mov	bx,cs
	mov	ds,bx
	mov	dx,word ptr [bp-4]
	int	21h
	jb	no_driver
	mov	word ptr cs:drv_handle,ax
	mov	bx,ax
	mov	ah,3fh
	mov	cx,2400h
	mov	dx,word ptr cs:blk_driver+2
	mov	ds,dx
	mov	dx,100h
	int	21h
	mov	ah,3eh
	mov	bx,word ptr cs:drv_handle
	int	21h
	mov	ax,cs
	mov	es,ax
	mov	di,offset drv_putc
	mov	ax,word ptr cs:blk_driver+2
	mov	cx,17
drv_segs:
	add	di,2
	stosw
	loop	drv_segs
	mov	ax,word ptr cs:blk_driver+2
	mov	es,ax
	mov	di,word ptr cs:drv_blocks
	mov	ax,cs
	mov	ds,ax
	mov	si,offset blk_pieces
	mov	cx,offset blk_end
	sub	cx,si
	rep	movsb
	mov	al,byte ptr cs:has_mouse
	stosb
	pop	es
	pop	ds
	ret
no_driver:
	call	video_done_
	mov	ax,cs
	mov	ds,ax
	mov	dx,offset msg_driver
	mov	ah,9
	int	21h
	mov	ax,4c01h
	int	21h
	ret

msg_driver	db	13,10,7,'Unable to load display driver',0,10,'$'
loops_tenth	dw	400,0		; loop counts for wait_tenth (low, high)
loops_short	dw	40,0		; for wait_short
loops_tiny	dw	400		; for wait_tiny

; Measure how often a loop runs in one tick of the BIOS clock (55 ms).
time_loops:
	push	ds
	push	si
	push	ax
	push	bx
	push	cx
	push	dx
	mov	cx,0
	mov	ds,cx
	mov	bx,46ch
	mov	si,cx
	mov	dx,word ptr [bx]
tl_sync:
	cmp	dx,word ptr [bx]
	je	tl_sync
	mov	dx,word ptr [bx]
tl_count:
	add	cx,1
	jae	tl_same
	inc	si
tl_same:
	cmp	dx,word ptr [bx]
	je	tl_count
	push	si
	push	cx
	mov	dx,si
	mov	ax,cx
	mov	cx,0dch
	div	cx
	cmp	dx,6eh
	jl	tl_tiny
	inc	ax
tl_tiny:
	sub	ax,2
	mov	word ptr cs:loops_tiny,ax
	pop	ax
	pop	bx
	mov	si,2
	mul	si
	mov	word ptr cs:loops_tenth,ax
	mov	cx,dx
	mov	ax,bx
	mul	si
	add	ax,cx
	mov	word ptr cs:loops_tenth+2,ax
	mov	ax,word ptr cs:loops_tenth
	mov	dx,word ptr cs:loops_tenth+2
	mov	bx,84h
	div	bx
	cmp	dx,5
	jle	tl_short
	inc	ax
tl_short:
	xor	bx,bx
	mov	word ptr cs:loops_short,ax
	sub	word ptr cs:loops_tenth,ax
	sbb	word ptr cs:loops_tenth+2,bx
	mov	word ptr cs:loops_short+2,0
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	pop	si
	pop	ds
	ret

zero	dw	0		; to have something to compare with

; Not used: wait cx times 1/4 ms.
wait_n:
	call	wait_tiny
	loop	wait_n
	ret

wait_tiny:
	push	ds
	push	bx
	push	cx
	push	cs
	pop	ds
	mov	bx,offset zero
	mov	cx,word ptr cs:loops_tiny
wait_tiny_1:
	sub	cx,1
	jne	wait_tiny_2
	nop
wait_tiny_2:
	cmp	cx,word ptr [bx]
	jne	wait_tiny_1
	pop	cx
	pop	bx
	pop	ds
	ret

; Allocate the blocks, mark the screen as uncovered, and clear the window list.
get_memory:
	cmp	word ptr [bp-2],0
	jne	gm_sizes
	jmp	gm_windows
gm_sizes:
	mov	ax,400h
	mov	cl,4
	shr	ax,cl
	cmp	byte ptr cs:is_ega,1
	je	gm_font0
	shl	ax,1
	cmp	byte ptr cs:is_tandy,1
	jne	gm_font0
	shl	ax,1
gm_font0:
	mov	word ptr cs:blk_font0,ax
	mov	ax,1000h
	mov	cl,4
	shr	ax,cl
	cmp	byte ptr cs:is_ega,1
	je	gm_fonts
	cmp	byte ptr cs:is_tandy,1
	je	gm_fonts
	shr	ax,1
gm_fonts:
	mov	word ptr cs:blk_font1,ax
	mov	word ptr cs:blk_font2,ax
	mov	word ptr cs:blk_font3,ax
	mov	word ptr cs:blk_font4,ax
	lea	si,blk_pieces
gm_next:
	mov	bx,word ptr cs:[si]
	or	bx,bx
	je	gm_cells
	mov	ah,48h
	push	si
	int	21h
	pop	si
	jb	gm_fail
	mov	word ptr cs:[si+2],ax
	add	si,4
	jmp	gm_next
gm_fail:
	call	free_blocks
	mov	ax,cs
	mov	ds,ax
	mov	dx,offset msg_memory
	mov	ah,9
	int	21h
	mov	ax,4c01h
	int	21h
gm_cells:
	push	es
	push	di
	mov	ax,word ptr cs:blk_cells+2
	mov	es,ax
	mov	di,0
	mov	cx,1000
	mov	al,80h
	rep	stosb
	pop	di
	pop	es
gm_windows:
	mov	cx,33
	push	ds
	push	es
	mov	ax,cs
	mov	es,ax
	xor	ax,ax
	lea	di,win_list
	rep	stosw
	pop	es
	pop	ds
	ret

msg_memory	db	13,10,7,'Unable to allocate sufficient memory to run.',0,10,'$'

; Free the blocks before si.
free_blocks:
	push	es
free_blocks_1:
	sub	si,4
	mov	bx,word ptr cs:[si]
	or	bx,bx
	je	free_blocks_2
	mov	bx,word ptr cs:[si+2]
	mov	es,bx
	mov	ah,49h
	push	si
	int	21h
	pop	si
	jmp	free_blocks_1
free_blocks_2:
	pop	es
	ret

free_memory:
	push	es
	push	si
	lea	si,blk_end
	call	free_blocks
	pop	si
	pop	es
	ret

find_mouse:
	mov	ax,word ptr [bp+4]
	cmp	ax,4
	je	find_mouse_1
	mov	ax,3533h
	int	21h
	mov	ax,es
	or	ax,bx
	je	find_mouse_1
	cmp	byte ptr es:[bx],0cfh
	je	find_mouse_1
	mov	ax,0
	int	33h
	mov	byte ptr cs:has_mouse,al
	or	al,al
	je	find_mouse_1
	or	word ptr [bp-2],1000h
find_mouse_1:
	ret

; load_font(fd, n): [bp+4] fd, [bp+6] font 0-4.
load_font_:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	mov	ax,word ptr [bp+6]
	or	ax,ax
	jne	lf_color
	mov	cx,400h
	cmp	byte ptr cs:is_ega,1
	je	lf_font0
	shl	cx,1
	cmp	byte ptr cs:is_tandy,1
	jne	lf_font0
	shl	cx,1
lf_font0:
	mov	bx,word ptr cs:blk_font0+2
	jmp	short lf_read
lf_color:
	mov	cx,1000h
	cmp	byte ptr cs:is_ega,1
	je	lf_which
	cmp	byte ptr cs:is_tandy,1
	je	lf_which
	shr	cx,1
lf_which:
	mov	bx,word ptr cs:blk_font1+2
	dec	ax
	je	lf_read
	mov	bx,word ptr cs:blk_font2+2
	dec	ax
	je	lf_read
	mov	bx,word ptr cs:blk_font3+2
	dec	ax
	je	lf_read
	mov	bx,word ptr cs:blk_font4+2
lf_read:
	mov	ds,bx
	xor	dx,dx
	mov	bx,word ptr [bp+4]
	mov	ah,3fh
	int	21h
	jb	lf_error
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
lf_error:
	mov	ax,cs
	mov	ds,ax
	mov	dx,offset msg_font
	mov	ah,9
	int	21h
	mov	ax,4c01h
	int	21h

msg_font	db	7,13,10,'I/O error loading font',13,10,'$'

; set_glyphs(data, font, first, count): copy glyphs into a font (not font 0).
;   [bp+4] data, [bp+6] font, [bp+8] first, [bp+10] count
set_glyphs_:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	push	di
	mov	ax,word ptr [bp+6]
	or	ax,ax
	jne	sg_color
	jmp	short sg_exit
sg_color:
	mov	cx,32
	cmp	byte ptr cs:is_ega,1
	je	sg_which
	cmp	byte ptr cs:is_tandy,1
	je	sg_which
	shr	cx,1
sg_which:
	mov	bx,word ptr cs:blk_font1+2
	dec	ax
	je	sg_copy
	mov	bx,word ptr cs:blk_font2+2
	dec	ax
	je	sg_copy
	mov	bx,word ptr cs:blk_font3+2
	dec	ax
	je	sg_copy
	mov	bx,word ptr cs:blk_font4+2
sg_copy:
	mov	es,bx
	push	cx
	mov	ax,word ptr [bp+10]
	mul	cl
	mov	cx,ax
	pop	bx
	mov	ax,word ptr [bp+8]
	mul	bl
	mov	di,ax
	mov	si,word ptr [bp+4]
	rep	movsb
sg_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
