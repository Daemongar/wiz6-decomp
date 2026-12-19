; keys.inc: Keyboard. Keys are read through DOS and kept until a caller accepts them.

nkeys	dw	0
keybuf	db	22 dup (0)

; int key_ready(kind): is there a key of this kind? Others are thrown away.
;   [bp+4] kind: 0 any key, 1 letters, signs and arrows, 2 digits; 1 and 2 also take Enter,
;   Escape and backspace
key_ready_:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	cld
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	call	next_seeds		; waiting for a key makes the random numbers random
	lea	si,nkeys
kr_next:
	mov	bx,word ptr [si]
	or	bx,bx
	je	kr_poll
	mov	ax,word ptr [bp+4]
	cmp	al,0
	je	kr_yes
	cmp	al,2
	je	kr_digits
	mov	al,byte ptr [si+2]
	cmp	al,8
	je	kr_yes
	cmp	al,9
	je	kr_yes
	cmp	al,0ah
	je	kr_yes
	cmp	al,0bh
	je	kr_yes
	cmp	al,1bh
	je	kr_yes
	cmp	al,0dh
	je	kr_yes
	cmp	al,20h
	jb	kr_drop
	cmp	al,60h
	jae	kr_drop
	jmp	kr_yes
kr_digits:
	mov	al,byte ptr [si+2]
	cmp	al,8
	je	kr_yes
	cmp	al,1bh
	je	kr_yes
	cmp	al,0dh
	je	kr_yes
	cmp	al,30h
	jb	kr_drop
	cmp	al,3ah
	jae	kr_drop
	jmp	short kr_yes
kr_again:
	jmp	kr_next
kr_yes:
	mov	ax,1
kr_exit:
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
kr_drop:
	dec	word ptr [si]
	push	si
	push	di
	add	si,3
	mov	di,si
	dec	di
	mov	cx,20
	rep	movsb
	pop	di
	pop	si
	jmp	kr_next
kr_poll:
	mov	ah,1
	int	16h
	mov	ax,0
	je	kr_exit
	mov	ax,1
	cmp	word ptr [bp+4],0
	je	kr_exit
	mov	ah,7			; read a key without showing it
	int	21h
	mov	bx,word ptr [si]
	mov	byte ptr [bx+si+2],al
	inc	word ptr [si]
	cmp	al,0
	je	kr_special
	cmp	al,61h
	jb	kr_again
	cmp	al,7bh
	jae	kr_again
	and	word ptr [bx+si+2],0dfh	; small letters to capitals
	jmp	kr_again
kr_special:
	mov	ah,7
	int	21h
	mov	bx,word ptr [si]
	mov	byte ptr [bx+si+1],8	; arrows are 8 left, 9 up, 10 right, 11 down
	cmp	al,4bh
	je	kr_again
	mov	byte ptr [bx+si+1],9
	cmp	al,48h
	je	kr_again
	mov	byte ptr [bx+si+1],0ah
	cmp	al,4dh
	je	kr_again
	mov	byte ptr [bx+si+1],0bh
	cmp	al,50h
	je	kr_again
	mov	byte ptr [bx+si+1],0
	dec	word ptr [si]
	jmp	kr_poll

; int read_key(kind): wait for a key of this kind.
read_key_:
	push	bp
	mov	bp,sp
	push	si
	push	ds
	push	es
	cld
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	lea	si,nkeys
rk_next:
	mov	bx,word ptr [si]
	or	bx,bx
	je	rk_wait
	mov	ax,word ptr [bp+4]
	cmp	al,0
	je	rk_yes
	cmp	al,2
	je	rk_digits
	mov	al,byte ptr [si+2]
	cmp	al,8
	je	rk_yes
	cmp	al,9
	je	rk_yes
	cmp	al,0ah
	je	rk_yes
	cmp	al,0bh
	je	rk_yes
	cmp	al,1bh
	je	rk_yes
	cmp	al,0dh
	je	rk_yes
	cmp	al,20h
	jb	rk_drop
	cmp	al,60h
	jae	rk_drop
	jmp	rk_yes
rk_digits:
	mov	al,byte ptr [si+2]
	cmp	al,8
	je	rk_yes
	cmp	al,1bh
	je	rk_yes
	cmp	al,0dh
	je	rk_yes
	cmp	al,30h
	jb	rk_drop
	cmp	al,3ah
	jae	rk_drop
	jmp	short rk_yes
rk_again:
	jmp	rk_next
rk_yes:
	dec	word ptr [si]
	mov	al,byte ptr [si+2]
	mov	ah,0
rk_exit:
	pop	es
	pop	ds
	pop	si
	mov	sp,bp
	pop	bp
	ret
rk_drop:
	dec	word ptr [si]
	push	si
	push	di
	add	si,3
	mov	di,si
	dec	di
	mov	cx,20
	rep	movsb
	pop	di
	pop	si
	jmp	rk_next
rk_wait:
	cmp	byte ptr cs:sound_done,0	; DOS can't be called while a sound has the timer
	je	rk_wait
	mov	ah,7
	int	21h
	mov	ah,0
	cmp	word ptr [bp+4],0
	je	rk_exit
	mov	bx,word ptr [si]
	mov	byte ptr [bx+si+2],al
	inc	word ptr [si]
	cmp	al,0
	je	rk_special
	cmp	al,61h
	jb	rk_again
	cmp	al,7bh
	jae	rk_again
	and	word ptr [bx+si+2],0dfh
	jmp	rk_again
rk_special:
	cmp	byte ptr cs:sound_done,0
	je	rk_special
	mov	ah,7
	int	21h
	mov	bx,word ptr [si]
	mov	byte ptr [bx+si+1],8
	cmp	al,4bh
	je	rk_again
	mov	byte ptr [bx+si+1],9
	cmp	al,48h
	je	rk_again
	mov	byte ptr [bx+si+1],0ah
	cmp	al,4dh
	je	rk_again
	mov	byte ptr [bx+si+1],0bh
	cmp	al,50h
	je	rk_again
	mov	byte ptr [bx+si+1],0
	dec	word ptr [si]
	jmp	rk_wait

; flush_keys(): forget the keys pressed so far, and the mouse clicks.
flush_keys_:
	push	bp
	mov	bp,sp
	push	di
	push	si
	mov	ax,0
	mov	word ptr cs:nkeys,ax
fk_next:
	mov	ah,1
	int	16h
	je	fk_done
	mov	ah,0
	int	16h
	jmp	fk_next
fk_done:
	call	dword ptr cs:drv_flush
	pop	si
	pop	di
	mov	sp,bp
	pop	bp
	ret

; wait_tenth(): about 110 ms.
wait_tenth_:
	push	bp
	mov	bp,sp
	push	ds
	push	cs
	pop	ds
	mov	bx,offset zero
	mov	cx,word ptr cs:loops_tenth
	mov	dx,word ptr cs:loops_tenth+2
wait_tenth_1:
	sub	cx,1
	jne	wait_tenth_2
	nop
wait_tenth_2:
	cmp	cx,word ptr [bx]
	jne	wait_tenth_1
	cmp	dx,word ptr [bx]
	je	wait_tenth_3
	dec	dx
	jmp	wait_tenth_1
wait_tenth_3:
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; wait_short(): about 1 ms.
wait_short_:
	push	bp
	mov	bp,sp
	push	ds
	push	cs
	pop	ds
	mov	bx,offset zero
	mov	cx,word ptr cs:loops_short
	mov	dx,word ptr cs:loops_short+2
wait_short_1:
	sub	cx,1
	jne	wait_short_2
	nop
wait_short_2:
	cmp	cx,word ptr [bx]
	jne	wait_short_1
	cmp	dx,word ptr [bx]
	je	wait_short_3
	dec	dx
	jmp	wait_short_1
wait_short_3:
	pop	ds
	mov	sp,bp
	pop	bp
	ret
