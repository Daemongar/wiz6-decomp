; cgapics.inc: Pictures from .PIC files. The same for CGA and Hercules.

; unpack: Unpack a picture into a slot. [bp+12] file, [bp+14] position, long (the caller's length
;   at [bp+18] is not used), [bp+22] slot; [bp-2] segment of the slot
; The .PIC files are the same for all cards, so the tiles are then changed from four planes
; to two bits per dot.
unpack:
	push	bp
	mov	bp,sp
	sub	sp,8
	push	ds
	push	es
	push	si
	push	di
	mov	ax,word ptr [bp+22]
	shl	ax,1
	mov	bx,offset slots
	add	bx,ax
	mov	ax,word ptr cs:[bx]
	mov	bx,word ptr cs:blk_slots+2
	add	bx,ax
	mov	word ptr [bp-2],bx
	mov	es,bx
	mov	ds,word ptr cs:blk_load+2
	mov	ah,42h			; go to the position
	mov	al,0
	mov	bx,word ptr [bp+12]
	mov	cx,word ptr [bp+16]
	mov	dx,word ptr [bp+14]
	int	21h
	xor	di,di
unpack_read:
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	cx,1000h		; 4 KB
	mov	ah,3fh
	int	21h
	xor	si,si
unpack_run:
	cmp	si,0fffh
	jae	unpack_read
	xor	cx,cx
	lodsb
	or	al,al
	je	unpack_tiles		; 0: the end
	test	al,80h
	jne	unpack_rep
	mov	cl,al
	rep	movsb			; this many bytes as they are
	jmp	unpack_run
unpack_rep:
	neg	al			; one byte, many times
	mov	cl,al
	lodsb
	rep	stosb
	jmp	unpack_run
unpack_tiles:
	mov	ax,di
	sub	ax,600			; the headers, 25 of 24 bytes, stay as they are
	mov	cl,5
	shr	ax,cl			; bytes to tiles
	mov	cx,ax
	mov	si,600
	mov	bx,offset cga_dots
	mov	es,word ptr [bp-2]
	mov	ax,cs
	mov	ds,ax
	mov	word ptr [bp-4],si
unpack_tile:
	push	cx
	mov	si,word ptr [bp-4]
	call	pack_tile
	add	word ptr [bp-4],32
	pop	cx
	loop	unpack_tile
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

tile	db	32 dup (0)

; Change the tile at es:si: 16 bytes of dots, then 16 with a mask, 11 for a see-through dot.
;   bx: cga_dots
; For every two dots of a line, the two bits of each plane together are the index into
; cga_dots, which has the two dots in its low four bits; its second half is for the mask.
pack_tile:
	push	si
	mov	di,offset tile
	mov	cx,8
pack_line:
	push	cx			; dots 0 and 1
	mov	cl,6
	mov	ah,byte ptr es:[si]
	mov	ch,0c0h
	and	ah,ch
	shr	ah,cl
	mov	al,byte ptr es:[si+8]
	and	al,ch
	mov	cl,4
	shr	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	shr	al,1
	shr	al,1
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	or	ah,al
	mov	al,ah
	push	ax
	xlat	byte ptr [bx]
	mov	cl,4
	shl	al,cl
	mov	byte ptr [di],al
	pop	ax
	add	bx,256
	xlat	byte ptr [bx]		; the mask
	shl	al,cl
	sub	bx,256
	mov	byte ptr [di+16],al
	mov	ch,30h
	mov	ah,byte ptr es:[si]
	and	ah,ch
	mov	cl,4			; dots 2 and 3
	shr	ah,cl
	mov	al,byte ptr es:[si+8]
	and	al,ch
	mov	cl,2
	shr	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	shl	al,1
	shl	al,1
	or	ah,al
	mov	al,ah
	push	ax
	xlat	byte ptr [bx]
	or	byte ptr [di],al
	pop	ax
	add	bx,256
	xlat	byte ptr [bx]
	sub	bx,256
	or	byte ptr [di+16],al
	inc	di
	mov	cl,2
	mov	ah,byte ptr es:[si]	; dots 4 and 5
	mov	ch,12
	and	ah,ch
	shr	ah,cl
	mov	al,byte ptr es:[si+8]
	and	al,ch
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	shl	al,1
	shl	al,1
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	mov	cl,4
	shl	al,cl
	or	ah,al
	mov	al,ah
	push	ax
	xlat	byte ptr [bx]
	mov	cl,4
	shl	al,cl
	mov	byte ptr [di],al
	pop	ax
	add	bx,256
	xlat	byte ptr [bx]
	shl	al,cl
	sub	bx,256
	mov	byte ptr [di+16],al
	mov	ch,3
	mov	ah,byte ptr es:[si]
	and	ah,ch
	mov	al,byte ptr es:[si+8]	; dots 6 and 7
	and	al,ch
	mov	cl,2
	shl	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	mov	cl,4
	shl	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	mov	cl,6
	shl	al,cl
	or	ah,al
	mov	al,ah
	push	ax
	xlat	byte ptr [bx]
	or	byte ptr [di],al
	pop	ax
	add	bx,256
	xlat	byte ptr [bx]
	sub	bx,256
	or	byte ptr [di+16],al
	inc	di
	inc	si
	pop	cx
	loop	pack_jump
	pop	di
	mov	si,offset tile
	mov	cx,32
	rep	movsb
	ret
pack_jump:
	jmp	pack_line

; frames: Draw a list of frames of a picture on top of each other.
;   [bp+12] slot, [bp+14] x, [bp+16] y, [bp+18] left edge, [bp+20] right edge, in dots,
;   [bp+22] 1 mirrored, 2 upside down, [bp+24] not 0: to the screen, does nothing here,
;   [bp+26] numbers of the frames, 0 ends the list
;   [bp-2], [bp-4] width and height in tiles, as in the first frame
; They are put together in blk_load: 32 bytes for each tile of 8 x 8 dots, 16 of them mask.
frames:
	push	bp
	mov	bp,sp
	sub	sp,16
	push	ds
	push	es
	push	si
	push	di
	push	ds
	pop	es
	push	es
	mov	ax,word ptr cs:blk_load+2
	mov	es,ax
	mov	di,0
	mov	cx,1400h
	mov	ax,255			; see-through
	rep	stosb
	pop	es
	mov	ax,word ptr [bp+12]
	shl	ax,1
	mov	bx,offset slots
	add	bx,ax
	mov	ax,word ptr cs:[bx]
	mov	bx,word ptr cs:blk_slots+2
	add	bx,ax
	mov	ds,bx
	mov	si,word ptr [bp+26]
	mov	al,byte ptr es:[si]
	dec	al
	mov	bl,24			; header: 24 bytes a frame
	mul	bl
	mov	bx,ax
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	mov	word ptr [bp-2],ax
	mov	cx,ax
	mov	al,byte ptr [bx+3]
	mov	word ptr [bp-4],ax
	or	ax,cx
	jne	frames_next
	jmp	frames_exit
frames_next:
	mov	si,word ptr [bp+26]
	inc	word ptr [bp+26]
	mov	al,byte ptr es:[si]
	or	al,al
	je	frames_mirror
	call	add_frame
	jmp	frames_next

; Mirrored: add_frame has the tiles in opposite order, so only the dots in them are left.
frames_mirror:
	test	word ptr [bp+22],1
	je	frames_turn
	push	es
	push	ds
	mov	ax,word ptr cs:blk_load+2
	mov	es,ax
	mov	ax,cs
	mov	ds,ax
	mov	di,0
	mov	ax,word ptr [bp-2]
	mov	bx,word ptr [bp-4]
	mul	bl
	mov	cl,5
	shl	ax,cl
	mov	cx,ax
	mov	bx,offset mirror
	shr	cx,1
frames_mbyte:
	mov	al,byte ptr es:[di]	; two bytes of a line change places
	xlat	byte ptr [bx]
	mov	ah,al
	mov	al,byte ptr es:[di+1]
	xlat	byte ptr [bx]
	stosb
	mov	al,ah
	stosb
	loop	frames_mbyte
	pop	ds
	pop	es
	jmp	frames_turn

; Upside down, in the same way.
frames_turn:
	test	word ptr [bp+22],2
	je	frames_left
	push	ds
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	cx,word ptr [bp-2]
	mov	ax,word ptr [bp-4]
	mul	cl
	mov	cx,ax
	mov	si,0
frames_tile:
	push	cx
	mov	cx,2
frames_lines:
	mov	ax,word ptr [si]
	xchg	word ptr [si+14],ax
	mov	word ptr [si],ax
	mov	ax,word ptr [si+2]
	xchg	word ptr [si+12],ax
	mov	word ptr [si+2],ax
	mov	ax,word ptr [si+4]
	xchg	word ptr [si+10],ax
	mov	word ptr [si+4],ax
	mov	ax,word ptr [si+6]
	xchg	word ptr [si+8],ax
	mov	word ptr [si+6],ax
	add	si,16
	loop	frames_lines
	pop	cx
	loop	frames_tile
	pop	ds

; Make everything left of the left edge see-through: [bp-6] dots to go, [bp-10] column of
; tiles, [bp-8] from the end of a tile to the same column in the next row
frames_left:
	mov	ax,word ptr [bp+14]
	cmp	ax,word ptr [bp+18]
	jl	frames_l1
	jmp	frames_right
frames_l1:
	mov	bx,word ptr [bp+18]
	sub	bx,ax
	mov	ax,word ptr [bp-2]
	mov	cl,3
	shl	ax,cl
	cmp	bx,ax
	jb	frames_l2
	jmp	frames_exit		; all of it
frames_l2:
	mov	word ptr [bp-6],bx
	mov	word ptr [bp-10],0
frames_lcol:
	mov	bx,word ptr [bp-6]
	or	bx,bx
	jne	frames_l3
	jmp	frames_right
frames_l3:
	mov	bx,word ptr [bp-6]
	cmp	bx,8			; a whole column of tiles?
	jb	frames_lpart
	sub	word ptr [bp-6],8
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_lfull:
	push	cx
	mov	cx,16
	mov	ax,0ffffh
	rep	stosw
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_lfull
	add	word ptr [bp-10],32
	jmp	frames_lcol
frames_lpart:
	mov	cx,word ptr [bp-6]
	shl	cx,1
	mov	ax,0ffffh
	shr	ax,cl
	xchg	ah,al
	mov	bx,ax
	not	bx
	mov	word ptr [bp-12],ax
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_lrow:
	push	cx
	mov	cx,8
	mov	ax,word ptr [bp-12]
	add	di,16			; only the mask
frames_lbyte:
	and	word ptr [di],ax
	or	word ptr [di],bx
	add	di,2
	loop	frames_lbyte
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_lrow

; And everything from the right edge on.
frames_right:
	mov	ax,word ptr [bp-2]
	mov	cl,3
	shl	ax,cl
	add	ax,word ptr [bp+14]
	mov	bx,word ptr [bp+20]
	cmp	ax,bx
	jae	frames_r1
	jmp	frames_place
frames_r1:
	cmp	bx,word ptr [bp+14]
	jg	frames_r2
	jmp	frames_exit		; all of it
frames_r2:
	sub	ax,bx
	mov	word ptr [bp-6],ax
	mov	bx,word ptr [bp-2]
	mov	cl,3
	shl	bx,cl
	sub	bx,ax
	mov	cl,3
	shr	bx,cl
	mov	cl,5
	shl	bx,cl
	mov	word ptr [bp-10],bx
frames_rcol:
	mov	bx,word ptr [bp-6]
	or	bx,bx
	jne	frames_r3
	jmp	frames_place
frames_r3:
	test	bx,7
	jne	frames_rpart
	sub	word ptr [bp-6],8
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_rfull:
	push	cx
	mov	cx,16
	mov	ax,0ffffh
	rep	stosw
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_rfull
	add	word ptr [bp-10],32
	jmp	frames_rcol
frames_rpart:
	mov	cx,word ptr [bp-6]
	and	cx,7
	sub	word ptr [bp-6],cx
	shl	cx,1
	mov	ax,0ffffh
	shl	ax,cl
	xchg	ah,al
	mov	bx,ax
	not	ax
	mov	word ptr [bp-12],ax
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_rrow:
	push	cx
	mov	cx,8
	mov	ax,word ptr [bp-12]
	add	di,16
frames_rbyte:
	and	word ptr [di],bx
	or	word ptr [di],ax
	add	di,2
	loop	frames_rbyte
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_rrow
	add	word ptr [bp-10],32
	jmp	frames_rcol
frames_place:
	cmp	word ptr [bp+24],0
	je	frames_addr
	jmp	frames_screen		; only the EGA can

; Address on the page, and how far to shift into the first byte (x can be negative).
;   [bp-6] bits to shift
frames_addr:
	mov	ax,word ptr [bp+16]
	shr	ax,1
	mov	bx,80
	mul	bx
	mov	di,ax
	test	word ptr [bp+16],1	; odd line?
	je	frames_col
	add	di,2000h
frames_col:
	mov	ax,word ptr [bp+14]
	test	ax,8000h
	je	frames_pos
	neg	ax
	mov	bx,ax
	mov	cl,2
	shr	ax,cl
	neg	ax
	add	di,ax
	and	bx,3
	je	frames_shift
	dec	di
frames_shift:
	mov	cx,4
	sub	cx,bx
	shl	cx,1
	and	cl,7
	jmp	short frames_draw
frames_pos:
	mov	cl,2
	shr	ax,cl
	add	di,ax
	mov	cx,word ptr [bp+14]
	and	cx,3
	shl	cx,1
frames_draw:
	mov	ax,0ff00h
	shr	ax,cl
	mov	word ptr [bp-6],cx
	xchg	ah,al
	mov	word ptr [bp-8],ax
	mov	bx,word ptr cs:blk_page+2
	mov	es,bx
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	si,0
	mov	cx,word ptr [bp-4]

; Row of tiles, tile, line.
frames_drow:
	push	cx
	push	di
	mov	cx,word ptr [bp-2]
frames_dtile:
	push	cx
	mov	cx,8
	push	di
	push	si

; First byte of the line, then the second. The mask is 1 where the page shows through.
frames_dline:
	push	cx
	mov	cx,word ptr [bp-6]
	mov	bh,byte ptr [si+16]
	mov	bl,255
	stc				; bx: where to draw, dx: where not
	rcr	bx,cl
	mov	dx,bx
	not	bx
	xchg	dh,dl
	mov	ah,byte ptr [si]
	shr	ax,cl
	and	ax,bx
	xchg	ah,al
	mov	word ptr [bp-10],ax
	mov	ax,word ptr es:[di]
	and	ax,dx
	or	ax,word ptr [bp-10]
	mov	word ptr es:[di],ax
	inc	di
	inc	si
	mov	bh,byte ptr [si+16]
	mov	bl,255
	stc
	rcr	bx,cl
	mov	dx,bx
	not	bx
	xchg	dh,dl
	mov	ah,byte ptr [si]
	shr	ax,cl
	and	ax,bx
	xchg	ah,al
	mov	word ptr [bp-10],ax
	mov	ax,word ptr es:[di]
	and	ax,dx
	or	ax,word ptr [bp-10]
	mov	word ptr es:[di],ax
	inc	si
	dec	di
	add	di,2000h		; to the odd line ...
	test	di,4000h
	je	frames_dnext
	sub	di,3fb0h		; ... or the even one after it
frames_dnext:
	pop	cx
	cmp	di,3680h		; below line 144, the maze view ends
	jb	frames_even
	jmp	frames_dend
frames_even:
	cmp	di,2000h
	jae	frames_dloop
	cmp	di,1680h
	jae	frames_dend
frames_dloop:
	loop	frames_dline
frames_dend:
	pop	si
	pop	di
	add	di,2
	add	si,32
	pop	cx
	loop	frames_jtile
	jmp	short frames_rend
frames_jtile:
	jmp	frames_dtile
frames_rend:
	pop	di
	add	di,320
	pop	cx
	cmp	di,3680h
	jb	frames_even2
	jmp	frames_done
frames_even2:
	cmp	di,2000h
	jae	frames_rloop
	cmp	di,1680h
	jae	frames_done
frames_rloop:
	loop	frames_jrow
frames_done:
	jmp	frames_exit
frames_jrow:
	jmp	frames_drow
frames_screen:
	jmp	frames_exit
frames_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; Add frame al to the picture in blk_load. ds: slot. [bp-6] place in the buffer, [bp-10] bit of
; the tile map, [bp-12] its byte, [bp-8] next tile in the file
add_frame:
	push	es
	dec	al
	mov	bl,24
	mul	bl
	mov	bx,ax
	mov	ax,0
	mov	word ptr [bp-6],ax
	test	word ptr [bp+22],2
	je	add_row0
	push	bx
	mov	ax,word ptr [bp-2]
	mov	cl,5
	shl	ax,cl
	mov	bx,word ptr [bp-4]
	dec	bx			; upside down: start with the last row
	mul	bx
	mov	word ptr [bp-6],ax
	pop	bx
add_row0:
	test	word ptr [bp+22],1
	je	add_start
	mov	ax,word ptr [bp-2]	; mirrored: the last column is first
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-16],ax
add_start:
	mov	si,word ptr [bx]
	mov	word ptr [bp-10],1
	lea	ax,[bx+4]
	mov	word ptr [bp-12],ax
	mov	cx,word ptr [bp-4]

; Skip a row without any tiles.
add_row:
	push	cx
	mov	bx,word ptr [bp-12]
	mov	dl,byte ptr [bp-10]
	mov	cx,word ptr [bp-2]
add_look:
	mov	al,byte ptr [bx]
	and	al,dl
	jne	add_tiles
	rol	dl,1
	cmp	dl,1
	jne	add_lnext
	inc	bx
add_lnext:
	loop	add_look
	mov	byte ptr [bp-10],dl
	mov	word ptr [bp-12],bx
	mov	ax,word ptr [bp-2]
	mov	cl,5
	shl	ax,cl
	add	word ptr [bp-6],ax
	mov	word ptr [bp-8],si
	jmp	add_end
add_tiles:
	mov	bx,word ptr [bp-12]
	mov	ax,word ptr cs:blk_load+2
	mov	es,ax
	mov	di,word ptr [bp-6]
	test	word ptr [bp+22],1
	je	add_go
	add	di,word ptr [bp-16]
add_go:
	mov	cx,word ptr [bp-2]
add_tile:
	push	cx
	mov	al,byte ptr [bx]
	and	al,byte ptr [bp-10]
	je	add_empty
	push	bx
	mov	cx,16
add_line:
	mov	bl,byte ptr [si+16]
	mov	bh,bl			; see-through dots keep what is there
	not	bl
	mov	al,byte ptr [si]
	and	al,bl
	mov	ah,byte ptr es:[di]
	and	ah,bh
	or	al,ah
	mov	byte ptr es:[di],al
	and	byte ptr es:[di+16],bh
	inc	si
	inc	di
	loop	add_line
	pop	bx
	add	si,16
	add	di,16
	jmp	short add_next
add_empty:
	add	di,32
add_next:
	mov	word ptr [bp-8],si
	pop	cx
	test	word ptr [bp+22],1
	je	add_bit
	sub	di,64
add_bit:
	rol	byte ptr [bp-10],1
	cmp	byte ptr [bp-10],1
	jne	add_more
	inc	bx
	inc	word ptr [bp-12]
add_more:
	loop	add_jtile
	test	word ptr [bp+22],1
	je	add_place
	mov	ax,word ptr [bp-2]
	mov	cl,5
	shl	ax,cl
	add	di,ax
	add	di,32
add_place:
	mov	word ptr [bp-6],di
	jmp	short add_end
add_jtile:
	jmp	add_tile
add_end:
	test	word ptr [bp+22],2
	je	add_rows
	mov	ax,word ptr [bp-2]	; upside down: two rows back
	mov	cl,5
	shl	ax,cl
	sub	word ptr [bp-6],ax
	sub	word ptr [bp-6],ax
add_rows:
	mov	si,word ptr [bp-8]
	pop	cx
	loop	add_jrow
	pop	es
	ret
add_jrow:
	jmp	add_row

; For pack_tile: colors of two dots, then their mask.
cga_dots	db	0,3,0ch,0fh,1,2,0dh,0eh,4,7,8,0bh,5,6,9,0ah
	db	2,3,0eh,0fh,1,1,0dh,0dh,6,7,0ah,0bh,5,5,9,9
	db	8,0bh,0ch,0fh,9,0ah,0dh,0eh,4,7,4,7,5,6,5,6
	db	0ah,0bh,0eh,0fh,9,9,0dh,0dh,6,7,6,7,5,5,5,5
	db	2,1,0eh,0dh,2,2,0eh,0eh,6,5,0ah,9,6,6,0ah,0ah
	db	2,2,0eh,0eh,1,0,0dh,0ch,6,6,0ah,0ah,5,4,9,8
	db	0ah,9,0eh,0dh,0ah,0ah,0eh,0eh,6,5,6,5,6,6,6,6
	db	0ah,0ah,0eh,0eh,9,8,0dh,0ch,6,6,6,6,5,4,5,4
	db	8,0bh,4,7,9,0ah,5,6,8,0bh,8,0bh,9,0ah,9,0ah
	db	0ah,0bh,6,7,9,9,5,5,0ah,0bh,0ah,0bh,9,9,9,9
	db	8,0bh,8,0bh,9,0ah,9,0ah,4,7,0,3,5,6,1,2
	db	0ah,0bh,0ah,0bh,9,9,9,9,6,7,2,3,5,5,1,1
	db	0ah,9,6,5,0ah,0ah,6,6,0ah,9,0ah,9,0ah,0ah,0ah,0ah
	db	0ah,0ah,6,6,9,8,5,4,0ah,0ah,0ah,0ah,9,8,9,8
	db	0ah,9,0ah,9,0ah,0ah,0ah,0ah,6,5,2,1,6,6,2,2
	db	0ah,0ah,0ah,0ah,9,8,9,8,6,6,2,2,5,4,1,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,3,0,3,0,0,0,0,0,3,0,3
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,3,0,3,0,0,0,0,0,3,0,3
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0ch,0ch,0,0,0ch,0ch
	db	0,0,0,0,0,0,0,0,0,0,0ch,0ch,0,0,0ch,0ch
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,3,0,3,0,0,0,0,0,3,0,3
	db	0,0,0,0,0,0,0,0,0,0,0ch,0ch,0,0,0ch,0ch
	db	0,0,0,0,0,3,0,3,0,0,0ch,0ch,0,3,0ch,0fh
