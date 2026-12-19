; driver.inc: Calls into the graphics driver, which reads the parameters itself. See FORMATS.md.

; unpack_pic(fd, offset, length, slot)
unpack_pic_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_unpack
	mov	sp,bp
	pop	bp
	ret

; put_frames(slot, x, y, left, right, flip, direct, frames)
put_frames_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_frames
	mov	sp,bp
	pop	bp
	ret

; load_screen(fd)
load_screen_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_screen
	mov	sp,bp
	pop	bp
	ret

; load_pieces(fd)
load_pieces_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_pieces
	mov	sp,bp
	pop	bp
	ret

; fill_rect(rect, byte)
fill_rect_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_fill
	mov	sp,bp
	pop	bp
	ret

; show_rect(rect)
show_rect_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_show
	mov	sp,bp
	pop	bp
	ret

; draw_piece(piece, or, mirror)
draw_piece_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_piece
	mov	sp,bp
	pop	bp
	ret

; mouse_show()
mouse_show_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_mshow
	mov	sp,bp
	pop	bp
	ret

; mouse_hide()
mouse_hide_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_mhide
	mov	sp,bp
	pop	bp
	ret

; int mouse_poll(rects)
mouse_poll_:
	push	bp
	mov	bp,sp
	call	dword ptr cs:drv_mpoll
	mov	sp,bp
	pop	bp
	ret
