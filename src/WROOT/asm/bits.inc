; bits.inc: Arrays of bits and of small numbers, packed from the lowest bit of the first byte up.

; set_bit(array, index, value): [bp+4] array, [bp+6] index, [bp+8] value.
set_bit_:
	push	bp
	mov	bp,sp
	push	es
	push	si
	mov	si,word ptr [bp+4]
	mov	bx,word ptr [bp+6]
	mov	dx,bx
	mov	cl,3
	shr	bx,cl
	mov	cx,7
	and	cx,dx
	mov	al,1
	shl	al,cl
	mov	ah,al
	not	ah
	and	byte ptr [bx+si],ah
	cmp	word ptr [bp+8],0
	je	set_bit_1
	or	byte ptr [bx+si],al
set_bit_1:
	pop	si
	pop	es
	mov	sp,bp
	pop	bp
	ret

; int get_bit(array, index): [bp+4] array, [bp+6] index.
get_bit_:
	push	bp
	mov	bp,sp
	push	es
	push	si
	mov	si,word ptr [bp+4]
	mov	bx,word ptr [bp+6]
	mov	dx,bx
	mov	cl,3
	shr	bx,cl
	mov	cx,7
	and	cx,dx
	mov	al,1
	shl	al,cl
	test	byte ptr [bx+si],al
	je	get_bit_1
	mov	ax,1
	jmp	short get_bit_2
get_bit_1:
	xor	ax,ax
get_bit_2:
	pop	si
	pop	es
	mov	sp,bp
	pop	bp
	ret

; set_field(array, index, width, value): store a number of `width' bits. Right as long
; as it doesn't reach past the 16 bits from its first byte on.
;   [bp+4] array, [bp+6] index, [bp+8] width, [bp+10] value
set_field_:
	push	bp
	mov	bp,sp
	sub	sp,2
	push	ds
	push	si
	mov	ax,0ffffh
	mov	cx,word ptr [bp+8]
	mov	ch,cl
	mov	cl,10h
	sub	cl,ch
	shr	ax,cl
	mov	word ptr [bp-2],ax
	and	word ptr [bp+10],ax
	mov	si,word ptr [bp+4]
	mov	bx,word ptr [bp+6]
	mov	ax,word ptr [bp+8]
	mul	bx
	mov	dx,ax
	mov	bx,ax
	mov	cl,3
	shr	bx,cl
	mov	cx,7
	and	cx,dx
	mov	ax,word ptr [bp-2]
	shl	ax,cl
	shl	word ptr [bp+10],cl
	mov	dx,word ptr [bp+10]
	not	ax
	and	word ptr [bx+si],ax
	or	word ptr [bx+si],dx
	pop	si
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; int get_field(array, index, width): [bp+4] array, [bp+6] index, [bp+8] width.
get_field_:
	push	bp
	mov	bp,sp
	push	ds
	push	di
	push	si
	mov	ax,0ffffh
	mov	cx,word ptr [bp+8]
	mov	ch,cl
	mov	cl,10h
	sub	cl,ch
	shr	ax,cl
	mov	di,ax
	mov	si,word ptr [bp+4]
	mov	bx,word ptr [bp+6]
	mov	ax,word ptr [bp+8]
	mul	bx
	mov	dx,ax
	mov	bx,ax
	mov	cl,3
	shr	bx,cl
	mov	cx,7
	and	cx,dx
	mov	ax,di
	mov	dx,word ptr [bx+si]
	shr	dx,cl
	and	ax,dx
	pop	si
	pop	di
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; int bits_of(word, pos, width): [bp+4] word, [bp+6] pos, [bp+8] width.
bits_of_:
	push	bp
	mov	bp,sp
	push	es
	push	si
	mov	bx,word ptr [bp+4]
	mov	cx,word ptr [bp+6]
	shr	bx,cl
	mov	cx,word ptr [bp+8]
	mov	ch,cl
	mov	cl,10h
	sub	cl,ch
	mov	ax,0ffffh
	shr	ax,cl
	and	ax,bx
	pop	si
	pop	es
	mov	sp,bp
	pop	bp
	ret
