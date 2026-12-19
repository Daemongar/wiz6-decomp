; cgacurs.inc: Moving the arrow inside its nine cells. The same for CGA and Hercules.

; Shift dl lines of the arrow at si by cl dots into three cells each, 16 bytes apart.
shift_shape:
	mov	ch,cl
	shl	cl,1			; two bits for a dot
	test	cl,8
	jne	shift_byte
shift_line:
	push	dx
	mov	ax,word ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di],ah
	mov	byte ptr [di+1],al
	mov	ax,word ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+16],al
	mov	ax,word ptr [si]
	shr	ax,cl
	mov	byte ptr [di+17],al
	mov	ah,byte ptr [si]
	shr	ax,cl
	mov	byte ptr [di+32],al
	add	si,4
	add	di,2
	pop	dx
	dec	dl
	jne	shift_line
	mov	cl,ch
	ret

; More than three dots: one byte further, and the rest by bits.
shift_byte:
	sub	cl,8
shift_bline:
	push	dx
	mov	ax,word ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di+1],ah
	mov	byte ptr [di+16],al
	mov	ax,word ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+17],al
	mov	ax,word ptr [si]
	shr	ax,cl
	mov	byte ptr [di+32],al
	mov	ah,byte ptr [si]
	shr	ax,cl
	mov	byte ptr [di+33],al
	add	si,4
	add	di,2
	pop	dx
	dec	dl
	jne	shift_bline
	mov	cl,ch
	ret

; The same for its mask; what comes in from the left is empty.
shift_mask:
	mov	ch,cl
	shl	cl,1
	test	cl,8
	jne	smask_byte
smask_line:
	push	dx
	mov	ax,word ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di],ah
	mov	byte ptr [di+1],al
	mov	ax,word ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+16],al
	mov	ax,word ptr [si]
	shr	ax,cl
	mov	byte ptr [di+17],al
	mov	ah,byte ptr [si]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+32],al
	add	si,4
	add	di,2
	pop	dx
	dec	dl
	jne	smask_line
	mov	cl,ch
	ret
smask_byte:
	sub	cl,8
smask_bline:
	push	dx
	mov	ax,word ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di+1],ah
	mov	byte ptr [di+16],al
	mov	ax,word ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+17],al
	mov	ax,word ptr [si]
	shr	ax,cl
	mov	byte ptr [di+32],al
	mov	ah,byte ptr [si]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+33],al
	add	si,4
	add	di,2
	pop	dx
	dec	dl
	jne	smask_bline
	mov	cl,ch
	ret

; Draw the moved arrow on top of the background in work.
mix_shape:
	mov	si,offset shape_now
	mov	di,offset work
	mov	bx,offset mask_now
	mov	cx,144
mix_byte:
	lodsb
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	and	byte ptr [di],dh
	and	al,dl
	or	byte ptr [di],al
	inc	di
	inc	bx
	loop	mix_byte
	ret

; draw_cell: One of the cells under the cursor has changed: work has the new contents at offset
; cx. Save them in under, draw the cursor on top, and the cell at di on the screen.
draw_cell:
	push	di
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	push	cx
	mov	si,offset work
	mov	di,word ptr cs:under
	add	si,cx
	add	di,cx
	mov	cx,16
	rep	movsb
	pop	cx
	mov	si,offset shape_now
	mov	di,offset work
	mov	bx,offset mask_now
	add	bx,cx
	add	si,cx
	add	di,cx
	push	di
	mov	cx,16
draw_byte:
	mov	al,byte ptr [si]
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	and	byte ptr [di],dh
	and	al,dl
	or	byte ptr [di],al
	inc	si
	inc	di
	inc	bx
	loop	draw_byte
	pop	si
	pop	di
	call	put_cell
	ret
