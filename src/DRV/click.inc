; click.inc: Mouse events.

; The last click, for mpoll.
click_button	dw	0		; 0: none
click_x	dw	0
click_y	dw	0

; The mouse driver calls this with the event in ax, buttons in bx, position in cx and dx.
click	proc	far
	and	ax,0ah			; a button pressed?
	je	click_free
	mov	word ptr cs:click_button,bx
	mov	word ptr cs:click_x,cx
	mov	word ptr cs:click_y,dx
	cmp	cx,word ptr cs:last_x
	jne	click_free
	cmp	dx,word ptr cs:last_y
	jne	click_free
	ret
click_free:
	cmp	byte ptr cs:drawing,1	; end_draw will do it
	jne	move_to
	ret
click	endp
