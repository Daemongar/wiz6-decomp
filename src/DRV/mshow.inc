; mshow.inc: Showing the mouse cursor.

; mshow: Show the mouse cursor, and have click called at every mouse event.
mshow:
	push	bp
	mov	bp,sp
	cmp	byte ptr cs:has_mouse,0
	je	mshow_exit
	mov	ax,0			; reset the mouse
	int	33h
	push	ds
	push	es
	push	di
	push	si
	mov	ax,7			; range of x
	xor	cx,cx
	mov	dx,MOUSE_W-1
	int	33h
	mov	ax,8			; range of y
	xor	cx,cx
	mov	dx,199
	int	33h
	mov	ax,3			; where is it?
	int	33h
	mov	word ptr cs:new_x,cx
	mov	word ptr cs:new_y,dx
	mov	ax,cs
	push	ax
	call	move_cursor		; far, like the handler
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	byte ptr cs:cursor_on,1
	push	es
	mov	ax,14h			; exchange the event handler
	mov	bx,cs
	mov	es,bx
	mov	cx,11			; for: moved, left button, right button
	mov	dx,offset click
	int	33h
	pop	es
mshow_exit:
	mov	sp,bp
	pop	bp
	ret
