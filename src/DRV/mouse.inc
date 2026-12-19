; mouse.inc: Drawing next to the mouse cursor, clicks, and what is known about the cursor.

; end_draw: Drawing is over. If the mouse has moved meanwhile, move the cursor now.
end_draw:
	push	ds
	push	es
	push	si
	push	di
	cmp	byte ptr cs:cursor_on,1
	je	end_moved
	jmp	end_exit
end_moved:
	call	unmark_cells
	mov	ax,3			; where is the mouse now?
	int	33h
	cmp	word ptr cs:last_x,cx
	jne	end_move
	cmp	word ptr cs:last_y,dx
	je	end_exit
end_move:
	mov	ax,cs
	push	ax
	call	move_to
end_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	byte ptr cs:drawing,0
	ret

; begin_draw: The screen is about to change. Mark the cells the cursor is on, so that the
; drawing routines go through the cursor's buffers there; the cursor stays visible.
begin_draw:
	cmp	byte ptr cs:cursor_on,1
	jne	begin_exit
	mov	byte ptr cs:drawing,1
	push	ds
	push	si
	call	mark_cells
	pop	si
	pop	ds
begin_exit:
	ret

; mpoll: ax = number of the rectangle the mouse is in, from 1, or 0; negative after a click.
;   [bp+12] rectangles: first column and row, last column and row; ff ends the list
;   [bp-2] button, [bp-4] number
mpoll:
	push	bp
	mov	bp,sp
	sub	sp,4
	push	ds
	push	si
	mov	word ptr [bp-4],1
	xor	ax,ax
	cmp	byte ptr cs:cursor_on,0
	je	mpoll_exit
	mov	bx,word ptr cs:click_button	; was there a click?
	or	bx,bx
	je	mpoll_now
	mov	word ptr cs:click_button,0
	mov	word ptr [bp-2],bx
	mov	cx,word ptr cs:click_x
	mov	dx,word ptr cs:click_y
	jmp	short mpoll_where
mpoll_now:
	mov	ax,3
	int	33h
	xor	bx,bx
	mov	word ptr [bp-2],bx
mpoll_where:
	mov	bx,cx
	mov	cl,COL_SHIFT		; column
	shr	bx,cl
	mov	cl,3			; row
	shr	dx,cl
	mov	si,word ptr [bp+12]
mpoll_rect:
	cmp	byte ptr [si],255
	je	mpoll_none
	cmp	bl,byte ptr [si]
	jb	mpoll_next
	cmp	dl,byte ptr [si+1]
	jb	mpoll_next
	cmp	byte ptr [si+2],bl
	jb	mpoll_next
	cmp	byte ptr [si+3],dl
	jb	mpoll_next
	mov	ax,word ptr [bp-4]
	mov	bx,word ptr [bp-2]
	or	bx,bx			; no click: the number as it is
	je	mpoll_exit
	neg	ax
	jmp	short mpoll_exit
mpoll_next:
	add	si,4
	inc	word ptr [bp-4]
	jmp	mpoll_rect
mpoll_none:
	xor	ax,ax
mpoll_exit:
	pop	si
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; Position of the mouse, as drawn and now.
last_x	dw	0
last_y	dw	0
new_x	dw	0
new_y	dw	0

; The cursor is an arrow of 16 x 16 dots, so it touches up to 3 x 3 cells: their numbers,
; in blk_cells.
old_cells	dw	0,1,2,40,41,42,80,81,82
new_cells	dw	0,0,0,0,0,0,0,0,0

; What is on the screen under the cursor, and the buffer for its next place. They change
; roles with every move. The buffers hold nine cells one after the other.
under	dw	offset under_1
under_new	dw	offset under_2

; How many columns and rows there are from the first cell to the edge of the screen.
old_cols	db	0
old_rows	db	0
new_cols	db	0
new_rows	db	0

; Addresses of the nine cells on the screen.
old_addr	dw	0,1,2,ROW,ROW+STEP,ROW+2*STEP,2*ROW,2*ROW+STEP,2*ROW+2*STEP
new_addr	dw	0,0,0,0,0,0,0,0,0
under_1	db	CURBUF dup (0)
under_2	db	CURBUF dup (0)

; The picture being put together: background, then the cursor on top.
work	db	CURBUF dup (0)

; Shape and mask of the cursor, moved to its place inside the nine cells.
shape_now	db	CURBUF dup (0)
mask_now	db	MASKBUF dup (0)
