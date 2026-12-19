; cgafill.inc: Filling the hidden page. The same for CGA and Hercules.

	ret				; not used

; fill: Fill a rectangle of the hidden page. [bp+12] rect: width, height, x, y in characters,
;   [bp+14] the byte to fill with; [bp-2] pairs of lines, [bp-4] address, [bp-6] bytes per line
fill:
	push	bp
	mov	bp,sp
	sub	sp,6
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+12]
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	al,byte ptr [si+1]
	xor	ah,ah
	mov	cl,2
	shl	ax,cl
	mov	word ptr [bp-2],ax
	mov	al,byte ptr [si+3]
	xor	ah,ah
	mov	cl,2
	shl	ax,cl
	mov	bx,80
	mul	bx
	mov	bl,byte ptr [si+2]
	xor	bh,bh
	add	ax,bx
	add	ax,bx
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si]
	xor	ah,ah
	shl	ax,1
	mov	word ptr [bp-6],ax
	mov	al,byte ptr [bp+14]
fill_line:
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]	; even line
	rep	stosb
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,2000h		; odd line
	rep	stosb
	add	word ptr [bp-4],80
	dec	word ptr [bp-2]
	jne	fill_line
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
