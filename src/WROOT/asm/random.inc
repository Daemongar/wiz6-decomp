; random.inc

; int rand16(): 0 to 29997. Wichmann and Hill's generator: three small ones, each scaled to
; 0-9999 and added.
rand16_:
	push	bp
	mov	bp,sp
	push	di
	push	si
	call	next_seeds
	mov	ax,word ptr cs:seeds
	xor	dx,dx
	mov	bx,30269
	div	bx
	mov	ax,10000
	mul	dx
	mov	bx,30269
	div	bx
	and	ax,7fffh
	mov	cx,ax
	mov	ax,word ptr cs:seeds+2
	xor	dx,dx
	mov	bx,30307
	div	bx
	mov	ax,10000
	mul	dx
	mov	bx,30307
	div	bx
	and	ax,7fffh
	add	cx,ax
	and	cx,7fffh
	mov	ax,word ptr cs:seeds+4
	xor	dx,dx
	mov	bx,30323
	div	bx
	mov	ax,10000
	mul	dx
	mov	bx,30323
	div	bx
	and	ax,7fffh
	add	ax,cx
	and	ax,7fffh
	pop	si
	pop	di
	mov	sp,bp
	pop	bp
	ret

; Step the three seeds: x = 171x mod 30269, y = 172y mod 30307, z = 170z mod 30323.
next_seeds:
	push	ax
	push	bx
	push	cx
	push	dx
	mov	ax,word ptr cs:seeds
	cwd
	mov	bx,177
	idiv	bx
	mov	cx,dx
	mov	dx,2
	imul	dx
	mov	bx,ax
	mov	ax,171
	imul	cx
	sub	ax,bx
	jns	next_y
	add	ax,30269
next_y:
	mov	word ptr cs:seeds,ax
	mov	ax,word ptr cs:seeds+2
	cwd
	mov	bx,176
	idiv	bx
	mov	cx,dx
	mov	dx,35
	imul	dx
	mov	bx,ax
	mov	ax,172
	imul	cx
	sub	ax,bx
	jns	next_z
	add	ax,30307
next_z:
	mov	word ptr cs:seeds+2,ax
	mov	ax,word ptr cs:seeds+4
	cwd
	mov	bx,178
	idiv	bx
	mov	cx,dx
	mov	dx,63
	imul	dx
	mov	bx,ax
	mov	ax,170
	imul	cx
	sub	ax,bx
	jns	next_done
	add	ax,30323
next_done:
	mov	word ptr cs:seeds+4,ax
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret
