; window.inc: Windows. win_list holds them by layer, and blk_cells has a byte for each of the 40 x 25
; cells of the screen: the number of the window it belongs to (1 = top, 0 = none), plus 80h
; when it has to be drawn again.

; redraw_all(): draw what is out of date, windows and background.
redraw_all_:
	push	bp
	mov	bp,sp
	sub	sp,6
	push	es
	push	di
	push	si
	lea	di,win_list
ra_next:
	mov	si,word ptr cs:[di]
	or	si,si
	je	ra_background
	push	si
	call	win_draw_
	add	sp,2
	add	di,2
	jmp	ra_next
ra_background:
	call	dword ptr cs:drv_begin
	mov	ax,word ptr cs:blk_cells+2
	mov	es,ax
	mov	si,0
	mov	di,0
	mov	word ptr [bp-2],19h
	mov	cx,40
	cmp	byte ptr cs:is_ega,1
	je	ra_ega
	cmp	byte ptr cs:is_herc,1
	je	ra_herc
	cmp	byte ptr cs:is_tandy,1
	je	ra_tandy
	mov	word ptr [bp-4],2
	mov	word ptr [bp-6],0f0h
	jmp	short ra_cell
ra_herc:
	mov	word ptr [bp-4],2
	mov	word ptr [bp-6],64h
	add	di,654h
	jmp	short ra_cell
ra_tandy:
	mov	word ptr [bp-4],4
	mov	word ptr [bp-6],0a0h
	jmp	short ra_cell
ra_ega:
	mov	word ptr [bp-4],1
	mov	word ptr [bp-6],118h
ra_cell:
	mov	al,byte ptr es:[si]
	mov	ah,al
	and	al,0bfh
	cmp	al,80h
	jne	ra_skip
	call	dword ptr cs:drv_uncover
	and	byte ptr es:[si],3fh
ra_skip:
	inc	si
	add	di,word ptr [bp-4]
	loop	ra_cell
	dec	word ptr [bp-2]
	je	ra_exit
	mov	cx,40
	add	di,word ptr [bp-6]
	jmp	ra_cell
ra_exit:
	call	dword ptr cs:drv_end
	pop	si
	pop	di
	pop	es
	mov	sp,bp
	pop	bp
	ret

; win_draw(win): [bp+4] win. Draws the cells that are out of date, then the frame.
;   [bp-2] number of the window, [bp-4] screen address and [bp-6] cell of this row,
;   [bp-8] columns, [bp-10] rows left, [bp-12] x, [bp-14] and [bp-16] screen bytes from
;   one column and row to the next, [bp-18] 0 for drv_putc
win_draw_:
	push	bp
	mov	bp,sp
	sub	sp,12h
	push	ds
	push	es
	push	di
	push	si
	call	dword ptr cs:drv_begin
	mov	word ptr [bp-18],0
	cmp	byte ptr cs:is_ega,0
	jne	wd_ega
	cmp	byte ptr cs:is_herc,0
	jne	wd_herc
	cmp	byte ptr cs:is_tandy,0
	jne	wd_tandy
	mov	word ptr [bp-14],2
	mov	word ptr [bp-16],140h
	jmp	short wd_find
wd_tandy:
	mov	word ptr [bp-14],4
	mov	word ptr [bp-16],140h
	jmp	short wd_find
wd_ega:
	mov	word ptr [bp-14],1
	mov	word ptr [bp-16],140h
	jmp	short wd_find
wd_herc:
	mov	word ptr [bp-14],2
	mov	word ptr [bp-16],180
wd_find:
	mov	si,word ptr [bp+4]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
wd_find_1:
	cmp	si,bx
	je	wd_found
	or	bx,bx
	jne	wd_find_2
	jmp	wd_exit
wd_find_2:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	wd_find_1
wd_found:
	mov	word ptr [bp-2],dx
	mov	al,byte ptr [si+W_Y]
	mov	bl,40
	mul	bl
	mov	word ptr [bp-4],ax
	mov	bl,byte ptr [si+W_X]
	xor	bh,bh
	add	ax,bx
	mov	word ptr [bp-12],bx
	mov	word ptr [bp-6],ax
	mov	al,byte ptr [si]
	xor	ah,ah
	mov	word ptr [bp-8],ax
	mov	al,byte ptr [si+W_H]
	xor	ah,ah
	mov	word ptr [bp-10],ax
	lea	bx,[si+W_CELLS]
	cmp	byte ptr cs:is_herc,0
	je	wd_addr
	mov	al,byte ptr [si+W_Y]
	mov	bl,180
	mul	bl
	add	ax,word ptr [bp-12]
	add	ax,word ptr [bp-12]
	add	ax,654h
	lea	bx,[si+W_CELLS]
	jmp	short wd_start
wd_addr:
	mov	ax,word ptr [bp-4]
	mov	cl,3
	shl	ax,cl
	add	ax,word ptr [bp-12]
	cmp	byte ptr cs:is_ega,1
	je	wd_start
	add	ax,word ptr [bp-12]
	cmp	byte ptr cs:is_tandy,1
	jne	wd_start
	add	ax,word ptr [bp-12]
	add	ax,word ptr [bp-12]
wd_start:
	mov	word ptr [bp-4],ax
	mov	di,ax
	mov	ax,word ptr cs:blk_cells+2
	mov	es,ax
	mov	cx,word ptr [bp-8]
	mov	dx,word ptr [bp-2]
	or	dl,80h
	test	byte ptr [si+W_FLAGS],2	; a picture window?
	je	wd_text
	jmp	wd_picture
wd_text:
	mov	si,word ptr [bp-6]
wd_cell:
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_skip
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	ax,word ptr [bx]
	test	ah,0fh
	je	wd_plain
	cmp	ah,1
	je	wd_font
	cmp	ah,2
	je	wd_font
	cmp	ah,3
	je	wd_font
	cmp	ah,4
	je	wd_font
	mov	ax,cs
	mov	ds,ax
	mov	dx,offset msg_window
	mov	ah,9
	int	21h
	mov	ax,4cffh
	int	21h
wd_font:
	call	dword ptr cs:drv_putf
	add	sp,2
	jmp	short wd_skip
wd_plain:
	push	word ptr [bp-18]
	call	dword ptr cs:drv_putc
	add	sp,4
wd_skip:
	inc	si
	add	di,word ptr [bp-14]
	add	bx,2
	loop	wd_cell
	dec	word ptr [bp-10]
	je	wd_frame
	add	word ptr [bp-6],40
	mov	si,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,word ptr [bp-16]
	mov	word ptr [bp-4],di
	mov	cx,word ptr [bp-8]
	jmp	wd_cell

; The frame lies outside the window: frame[0-7] are top left, top, top right, left, right,
; bottom left, bottom, bottom right; 0 = leave out.
wd_frame:
	mov	si,word ptr [bp+4]
	cmp	byte ptr [si+W_FRAME+1],0
	jne	wd_sides
	cmp	byte ptr [si+W_FRAME+3],0
	jne	wd_sides
	cmp	byte ptr [si+W_FRAME+4],0
	jne	wd_sides
	cmp	byte ptr [si+W_FRAME+6],0
	jne	wd_sides
	jmp	wd_exit
wd_sides:
	call	win_bounds
	push	word ptr [bp-6]
	mov	ax,word ptr [bp-8]
	mov	bl,40
	mul	bl
	mov	word ptr [bp-4],ax
	add	word ptr [bp-6],ax
	push	word ptr [bp-10]
	pop	word ptr [bp-8]
	push	word ptr [bp-12]
	pop	word ptr [bp-10]
	pop	word ptr [bp-12]
	mov	bx,si
	cmp	byte ptr cs:is_herc,0
	je	wd_faddr
	mov	ax,word ptr [bp-10]
	mov	al,byte ptr [si+W_Y]
	cmp	byte ptr [si+W_FRAME+1],0
	je	wd_top
	dec	al
wd_top:
	mov	bl,180
	mul	bl
	add	ax,word ptr [bp-12]
	add	ax,word ptr [bp-12]
	add	ax,654h
	mov	bx,si
	jmp	short wd_frow
wd_faddr:
	mov	ax,word ptr [bp-4]
	mov	cl,3
	shl	ax,cl
	add	ax,word ptr [bp-12]
	cmp	byte ptr cs:is_ega,1
	je	wd_frow
	add	ax,word ptr [bp-12]
	cmp	byte ptr cs:is_tandy,1
	jne	wd_frow
	add	ax,word ptr [bp-12]
	add	ax,word ptr [bp-12]
wd_frow:
	mov	word ptr [bp-4],ax
	mov	di,ax
	mov	si,word ptr [bp-6]
	mov	cx,word ptr [bp-8]
	mov	dx,word ptr [bp-2]
	or	dl,80h
	cmp	byte ptr [bx+W_FRAME+1],0
	jne	wd_tleft
	jmp	wd_left
wd_tleft:
	dec	word ptr [bp-10]
	cmp	byte ptr [bx+W_FRAME],0
	je	wd_tright
	dec	cx
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_tright
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	al,byte ptr [bx+W_FRAME]
	mov	ah,1
	call	dword ptr cs:drv_putf
	add	sp,2
wd_tright:
	cmp	byte ptr [bx+W_FRAME+2],0
	je	wd_tnext
	dec	cx
wd_tnext:
	add	di,word ptr [bp-14]
	inc	si
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_tloop
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	al,byte ptr [bx+W_FRAME+1]
	mov	ah,1
	call	dword ptr cs:drv_putf
	add	sp,2
wd_tloop:
	loop	wd_tnext
	cmp	byte ptr [bx+W_FRAME+2],0
	je	wd_tend
	add	di,word ptr [bp-14]
	inc	si
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_tend
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	al,byte ptr [bx+W_FRAME+2]
	mov	ah,1
	call	dword ptr cs:drv_putf
	add	sp,2
wd_tend:
	add	word ptr [bp-6],40
	mov	si,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,word ptr [bp-16]
	mov	word ptr [bp-4],di
wd_left:
	cmp	byte ptr [bx+W_FRAME+3],0
	jne	wd_middle
	cmp	byte ptr [bx+W_FRAME+4],0
	jne	wd_middle
	jmp	wd_bottom
wd_middle:
	cmp	byte ptr [bx+W_FRAME+6],0
	je	wd_mrow
	dec	word ptr [bp-10]
wd_mrow:
	mov	si,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	mov	cx,word ptr [bp-8]
	dec	cx
	cmp	byte ptr [bx+W_FRAME+3],0
	je	wd_right
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_right
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	ah,1
	mov	al,byte ptr [bx+W_FRAME+3]
	call	dword ptr cs:drv_putf
	add	sp,2
wd_right:
	cmp	byte ptr [bx+W_FRAME+4],0
	je	wd_mnext
	add	di,cx
	cmp	byte ptr cs:is_ega,0
	jne	wd_rcell
	add	di,cx
	cmp	byte ptr cs:is_tandy,1
	jne	wd_rcell
	add	di,cx
	add	di,cx
wd_rcell:
	add	si,cx
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_mnext
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	ah,1
	mov	al,byte ptr [bx+W_FRAME+4]
	call	dword ptr cs:drv_putf
	add	sp,2
wd_mnext:
	dec	word ptr [bp-10]
	je	wd_bottom
	add	word ptr [bp-6],40
	mov	si,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,word ptr [bp-16]
	mov	word ptr [bp-4],di
	jmp	wd_mrow
wd_bottom:
	cmp	byte ptr [bx+W_FRAME+6],0
	jne	wd_brow
	jmp	wd_exit
wd_brow:
	add	word ptr [bp-6],40
	mov	si,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,word ptr [bp-16]
	mov	word ptr [bp-4],di
	mov	cx,word ptr [bp-8]
	cmp	byte ptr [bx+W_FRAME+5],0
	je	wd_bmid
	dec	cx
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_bmid
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	al,byte ptr [bx+W_FRAME+5]
	mov	ah,1
	call	dword ptr cs:drv_putf
	add	sp,2
wd_bmid:
	cmp	byte ptr [bx+W_FRAME+7],0
	je	wd_bnext
	dec	cx
wd_bnext:
	add	di,word ptr [bp-14]
	inc	si
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_bloop
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	al,byte ptr [bx+W_FRAME+6]
	mov	ah,1
	call	dword ptr cs:drv_putf
	add	sp,2
wd_bloop:
	loop	wd_bnext
	cmp	byte ptr [bx+W_FRAME+7],0
	je	wd_exit
	add	di,word ptr [bp-14]
	inc	si
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_exit
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	mov	al,byte ptr [bx+W_FRAME+7]
	mov	ah,1
	call	dword ptr cs:drv_putf
	add	sp,2
wd_exit:
	call	dword ptr cs:drv_end
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

msg_window	db	7,13,10,'Invalid font in refreshwindow',13,10,'$'

; A picture window (flag 2) has no characters: show the hidden page.
wd_picture:
	mov	si,word ptr [bp-6]
wd_pcell:
	mov	al,byte ptr es:[si]
	and	al,0bfh
	cmp	dl,al
	jne	wd_pskip
	mov	ah,byte ptr es:[si]
	push	ax
	and	byte ptr es:[si],3fh
	call	dword ptr cs:drv_page
	add	sp,2
wd_pskip:
	inc	si
	add	di,word ptr [bp-14]
	loop	wd_pcell
	dec	word ptr [bp-10]
	je	wd_pdone
	add	word ptr [bp-6],40
	mov	si,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,word ptr [bp-16]
	mov	word ptr [bp-4],di
	mov	cx,word ptr [bp-8]
	jmp	wd_pcell
wd_pdone:
	cmp	byte ptr cs:is_ega,0
	je	wd_toframe
	mov	dx,3c4h			; EGA: all planes again
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,0fh
	out	dx,al
wd_toframe:
	jmp	wd_frame

; win_add(win): [bp+4] win. Put a window in the list, below those with a higher layer,
; and mark its cells.
win_add_:
	push	bp
	mov	bp,sp
	sub	sp,0ch
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	mov	dx,1
	mov	al,byte ptr [si+W_LAYER]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	or	bx,bx
	jne	wa_find
	mov	word ptr cs:[di],si
	mov	word ptr [bp-2],di
	mov	word ptr [bp-4],dx
	jmp	short wa_cells
wa_find:
	cmp	al,byte ptr [bx+W_LAYER]
	ja	wa_insert
	cmp	bx,si
	jne	wa_below
	jmp	wa_exit
wa_below:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	or	bx,bx
	je	wa_insert
	jmp	wa_find
wa_insert:
	mov	word ptr [bp-2],di
	mov	word ptr [bp-4],dx
wa_shift:
	mov	ax,word ptr cs:[di]
	mov	word ptr cs:[di],si
	or	si,si
	je	wa_cells
	mov	si,ax
	add	di,2
	jmp	wa_shift
wa_cells:
	push	ds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	si,0
	mov	cx,1000
	mov	bx,word ptr [bp-4]
wa_renumber:
	mov	al,byte ptr [si]
	and	al,7fh
	cmp	al,bl
	jl	wa_keep
	inc	byte ptr [si]
wa_keep:
	inc	si
	loop	wa_renumber
	pop	ds
	mov	bx,word ptr [bp-2]
	mov	si,word ptr cs:[bx]
	mov	al,byte ptr [si+W_FLAGS]
	test	al,1
	jne	wa_exit
	call	win_bounds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,word ptr [bp-8]
	mov	bl,40
	mul	bl
	add	ax,word ptr [bp-6]
	mov	si,ax
	mov	bx,word ptr [bp-4]
	mov	al,bl
	or	al,80h
wa_row:
	push	si
	mov	cx,word ptr [bp-10]
wa_mark:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,0
	je	wa_take
	cmp	ah,bl
	jl	wa_next
wa_take:
	mov	byte ptr [si],al
wa_next:
	inc	si
	loop	wa_mark
	pop	si
	add	si,40
	dec	word ptr [bp-12]
	jne	wa_row
wa_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; win_remove(win): [bp+4] win. Take a window off the list, and give its cells to the
; windows below.
win_remove_:
	push	bp
	mov	bp,sp
	sub	sp,0ch
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
wr_find:
	cmp	si,bx
	je	wr_found
	or	bx,bx
	jne	wr_find_1
	jmp	wr_exit
wr_find_1:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	wr_find
wr_found:
	mov	word ptr [bp-2],di
	mov	word ptr [bp-4],dx
wr_shift:
	mov	ax,word ptr cs:[di+2]
	mov	word ptr cs:[di],ax
	add	di,2
	or	ax,ax
	jne	wr_shift
	push	ds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	si,0
	mov	cx,1000
	mov	al,80h
	mov	bx,word ptr [bp-4]
wr_renumber:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,bl
	jl	wr_next
	je	wr_free
	dec	byte ptr [si]
	jmp	short wr_next
wr_free:
	mov	byte ptr [si],al
wr_next:
	inc	si
	loop	wr_renumber
	pop	ds
	mov	di,word ptr [bp-2]
wr_window:
	mov	si,word ptr cs:[di]
	or	si,si
	je	wr_exit
	push	ds
	mov	al,byte ptr [si+W_FLAGS]
	test	al,1
	jne	wr_hidden
	call	win_bounds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,word ptr [bp-8]
	mov	bx,40
	mul	bl
	add	ax,word ptr [bp-6]
	mov	si,ax
	mov	bx,word ptr [bp-4]
wr_row:
	push	si
	mov	cx,word ptr [bp-10]
	mov	al,80h
	or	al,bl
wr_mark:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,0
	jne	wr_marked
	mov	byte ptr [si],al
wr_marked:
	inc	si
	loop	wr_mark
	pop	si
	add	si,40
	dec	word ptr [bp-12]
	jne	wr_row
wr_hidden:
	pop	ds
	add	di,2
	inc	word ptr [bp-4]
	jmp	wr_window
wr_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; Not used: put a window on top of those in its layer.
win_top:
	push	bp
	mov	bp,sp
	push	es
	push	si
	mov	si,word ptr [bp+4]
	push	si
	call	win_remove_
	call	win_add_
	add	sp,2
	pop	si
	pop	es
	mov	sp,bp
	pop	bp
	ret

; win_hide(win): [bp+4] win. Give its cells to the windows below; what is written to it
; is kept.
win_hide_:
	push	bp
	mov	bp,sp
	sub	sp,0ch
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
	or	byte ptr [si+W_FLAGS],1
wh_find:
	cmp	si,bx
	je	wh_found
	or	bx,bx
	jne	wh_find_1
	jmp	wh_exit
wh_find_1:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	wh_find
wh_found:
	mov	word ptr [bp-2],di
	mov	word ptr [bp-4],dx
	push	ds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	si,0
	mov	cx,1000
	mov	al,80h
	mov	bx,word ptr [bp-4]
wh_free:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,bl
	jne	wh_next
	mov	byte ptr [si],al
wh_next:
	inc	si
	loop	wh_free
	pop	ds
	add	word ptr [bp-2],2
	mov	di,word ptr [bp-2]
	inc	word ptr [bp-4]
wh_window:
	mov	si,word ptr cs:[di]
	or	si,si
	je	wh_exit
	push	ds
	mov	al,byte ptr [si+W_FLAGS]
	test	al,1
	jne	wh_hidden
	call	win_bounds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,word ptr [bp-8]
	mov	bx,40
	mul	bl
	add	ax,word ptr [bp-6]
	mov	si,ax
	mov	bx,word ptr [bp-4]
wh_row:
	push	si
	mov	cx,word ptr [bp-10]
	mov	al,80h
	or	al,bl
wh_mark:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,0
	jne	wh_marked
	mov	byte ptr [si],al
wh_marked:
	inc	si
	loop	wh_mark
	pop	si
	add	si,40
	dec	word ptr [bp-12]
	jne	wh_row
wh_hidden:
	pop	ds
	add	di,2
	inc	word ptr [bp-4]
	jmp	wh_window
wh_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; win_show(win): [bp+4] win. The opposite of win_hide.
win_show_:
	push	bp
	mov	bp,sp
	sub	sp,0ch
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	and	byte ptr [si+W_FLAGS],0feh
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
ws_find:
	cmp	si,bx
	je	ws_found
	or	bx,bx
	jne	ws_find_1
	jmp	ws_exit
ws_find_1:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	ws_find
ws_found:
	mov	word ptr [bp-2],di
	mov	word ptr [bp-4],dx
	mov	bx,word ptr [bp-2]
	mov	si,word ptr cs:[bx]
	call	win_bounds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,word ptr [bp-8]
	mov	bl,40
	mul	bl
	add	ax,word ptr [bp-6]
	mov	si,ax
	mov	bx,word ptr [bp-4]
	mov	al,bl
	or	al,80h
ws_row:
	push	si
	mov	cx,word ptr [bp-10]
ws_mark:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,0
	je	ws_take
	cmp	ah,bl
	jl	ws_next
ws_take:
	mov	byte ptr [si],al
ws_next:
	inc	si
	loop	ws_mark
	pop	si
	add	si,40
	dec	word ptr [bp-12]
	jne	ws_row
ws_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; The cells of window si with its frame: [bp-6] x, [bp-8] y, [bp-10] width, [bp-12] height.
win_bounds:
	mov	al,byte ptr [si+W_X]
	cbw
	mov	word ptr [bp-6],ax
	mov	al,byte ptr [si+W_Y]
	cbw
	mov	word ptr [bp-8],ax
	mov	al,byte ptr [si]
	cbw
	mov	word ptr [bp-10],ax
	mov	al,byte ptr [si+W_H]
	cbw
	mov	word ptr [bp-12],ax
	mov	cl,byte ptr [si+W_FRAME+1]
	or	cl,cl
	je	wb_left
	dec	word ptr [bp-8]
	inc	word ptr [bp-12]
wb_left:
	mov	cl,byte ptr [si+W_FRAME+3]
	or	cl,cl
	je	wb_bottom
	dec	word ptr [bp-6]
	inc	word ptr [bp-10]
wb_bottom:
	mov	cl,byte ptr [si+W_FRAME+6]
	or	cl,cl
	je	wb_right
	inc	word ptr [bp-12]
wb_right:
	mov	cl,byte ptr [si+W_FRAME+4]
	or	cl,cl
	je	wb_exit
	inc	word ptr [bp-10]
wb_exit:
	ret

; win_clear(win): [bp+4] win.
win_clear_:
	push	bp
	mov	bp,sp
	sub	sp,2
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	mov	ax,0
	push	ax
	push	ax
	mov	al,20h
	push	ax
	push	si
	call	win_fill_
	add	sp,8
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; win_fill(win, ch, font, color): [bp+4] win, [bp+6] ch, [bp+8] font, or 0 for the plain
; font in [bp+10] color.
win_fill_:
	push	bp
	mov	bp,sp
	sub	sp,2
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
wf_find:
	cmp	si,bx
	je	wf_found
	or	bx,bx
	jne	wf_find_1
	jmp	wf_exit
wf_find_1:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	wf_find
wf_found:
	mov	byte ptr [si+W_CX],0
	mov	byte ptr [si+W_CY],0
	mov	word ptr [bp-2],di
	push	ds
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	si,0
	mov	cx,1000
	mov	al,80h
	or	al,dl
	mov	bx,dx
wf_cells:
	mov	ah,byte ptr [si]
	and	ah,7fh
	cmp	ah,bl
	jne	wf_next
	or	byte ptr [si],80h
wf_next:
	inc	si
	loop	wf_cells
	pop	ds
	mov	ax,ds
	mov	es,ax
	mov	si,word ptr [bp+4]
	mov	al,byte ptr [si]
	mov	bl,byte ptr [si+W_H]
	mul	bl
	mov	cx,ax
	lea	di,[si+W_CELLS]
	cld
	mov	ax,word ptr [bp+8]
	or	ax,ax
	jne	wf_font
	mov	ax,word ptr [bp+10]
	mov	ah,al
	shl	ah,1
	shl	ah,1
	shl	ah,1
	shl	ah,1
	jmp	short wf_store
wf_font:
	mov	ah,al
wf_store:
	mov	al,byte ptr [bp+6]
	rep	stosw
wf_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
