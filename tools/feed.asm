; feed.asm: Runs WROOT.EXE with keys and mouse clicks from a file, and records what it does. replay.py
; assembles and uses it, with the game's own files or with ours; it needs nothing from the game but
; three pieces of WROOT's code that it looks for (fix_seeds, fix_herc).
;
; The game's random numbers step with every poll of the keyboard, and one of the three seeds comes
; from the clock. So the seed is set to a fixed number, and the events come after a number of polls
; and not after some time: the same file then always gives the same game, to the last dot.
;
; KEYS.BIN: a word of flags (1: there is a mouse, 2: don't save the screens), a word with the polls
;   before each event, then six bytes for each event: op, arg, x, y (words).
;   op 0: end, 1: key arg, 2: key with the code 0 and arg, 3: wait arg polls more,
;   4: mouse to x, y, 5: click button arg
; COVER.BIN, if it is there: the functions to look out for, see plant.
; FEED.LOG: 16 bytes for each event ('K', op, arg, video mode, the seeds, polls so far), for each
;   file opened ('O') or created ('C') (its name) and for each function that ran ('F', address).
; FEED.RAW: the screen before each event.
; If the game ends before the events do, it is started again.

codeseg	segment para public 'code'
	assume	cs:codeseg

start:
	mov	ax,cs
	mov	ds,ax
	cli
	mov	ss,ax
	mov	sp,offset stack_end
	sti
	mov	dx,offset f_keys
	mov	ax,3d00h
	int	21h
	jc	fail
	mov	bx,ax
	mov	cx,SCRIPT_MAX
	mov	dx,offset script
	mov	ah,3fh
	int	21h
	add	ax,offset script
	mov	word ptr lists,ax
	mov	word ptr used,ax
	mov	ah,3eh
	int	21h
	mov	dx,offset f_cover
	mov	ax,3d00h
	int	21h
	jc	no_cover
	mov	bx,ax
	mov	cx,COVER_MAX
	mov	dx,word ptr lists
	mov	ah,3fh
	int	21h
	add	word ptr used,ax
	mov	ah,3eh
	int	21h
	mov	byte ptr covering,1
no_cover:
	mov	dx,offset f_log
	mov	cx,0
	mov	ah,3ch
	int	21h
	jc	fail
	mov	word ptr log_fd,ax
	mov	dx,offset f_raw
	mov	cx,0
	mov	ah,3ch
	int	21h
	jc	fail
	mov	word ptr raw_fd,ax
	mov	ax,word ptr script+2
	mov	word ptr left,ax
	jmp	short go
fail:
	mov	ax,4c01h
	int	21h
go:
	mov	ax,cs
	mov	ds,ax
	mov	ax,word ptr next
	mov	word ptr began,ax
	mov	word ptr seed_ptr+2,0
	mov	word ptr handler+2,0
	mov	byte ptr half,0
	mov	byte ptr rooted,0
	mov	byte ptr seen_open,0
	mov	word ptr pending,0
	mov	ax,cs			; give back the rest of the memory
	mov	es,ax
	mov	bx,word ptr used
	add	bx,15
	mov	cl,4
	shr	bx,cl
	mov	ah,4ah
	int	21h
	jc	fail
	sub	ax,ax			; save all vectors
	mov	ds,ax
	mov	ax,cs
	mov	es,ax
	sub	si,si
	mov	di,offset vectors
	mov	cx,512
	cld
	rep	movsw
	mov	ds,ax
	mov	ax,word ptr vectors+21h*4
	mov	word ptr old21,ax
	mov	ax,word ptr vectors+21h*4+2
	mov	word ptr old21+2,ax
	mov	ax,word ptr vectors+16h*4
	mov	word ptr old16,ax
	mov	ax,word ptr vectors+16h*4+2
	mov	word ptr old16+2,ax
	mov	dx,offset new21
	mov	ax,2521h
	int	21h
	mov	dx,offset new3
	mov	ax,2503h
	int	21h
	mov	dx,offset new16
	mov	ax,2516h
	int	21h
	mov	dx,offset new33
	mov	ax,2533h
	int	21h
	mov	ax,cs
	mov	word ptr par+4,ax
	mov	word ptr par+8,ax
	mov	word ptr par+12,ax
	mov	es,ax
	mov	dx,offset f_game
	mov	bx,offset par
	mov	ax,4b00h
	int	21h
	mov	ax,cs
	cli
	mov	ss,ax
	mov	sp,offset stack_end
	sub	ax,ax			; put the vectors back
	mov	es,ax
	mov	ax,cs
	mov	ds,ax
	sub	di,di
	mov	si,offset vectors
	mov	cx,512
	cld
	rep	movsw
	mov	al,36h			; and the timer
	out	43h,al
	sub	al,al
	out	40h,al
	out	40h,al
	sti
	mov	ah,4dh
	int	21h
	or	ax,ax
	jne	go_exit
	mov	si,word ptr next	; events left? then play again
	cmp	byte ptr script[si],0
	je	go_exit
	cmp	si,word ptr began
	je	go_exit
	jmp	go
go_exit:
	mov	ah,4ch
	int	21h

f_keys	db	'KEYS.BIN',0
f_cover	db	'COVER.BIN',0
f_root	db	'WROOT'
covering	db	0
lists	dw	0			; where COVER.BIN is: right after the script
used	dw	0			; end of the memory in use
rooted	db	0
seen_open	db	0
pending	dw	0
f_log	db	'FEED.LOG',0
f_raw	db	'FEED.RAW',0
f_game	db	'WROOT.EXE',0
tail	db	0,13
par	dw	0
	dw	offset tail,0,5ch,0,6ch,0
log_fd	dw	0
raw_fd	dw	0
left	dw	0			; polls left before the next event
next	dw	4			; the next event, from script
began	dw	4			; the first event of this run of the game
half	db	0			; second byte of an extended key
polls	dw	0
seed_ptr	dw	0,0
old21	dw	0,0
old16	dw	0,0
mouse_x	dw	0
mouse_y	dw	0
handler	dw	0,0
hmask	dw	0
rec	db	16 dup (0)

; DOS: ah=7 takes a key; opening a file is noted.
new21:
	cmp	ah,7
	je	n21_key
	cmp	ah,3dh
	je	n21_note
	cmp	ah,3ch
	je	n21_note
	cmp	ah,3eh
	jne	n21_other
	jmp	n21_close
n21_note:
	jmp	n21_open
n21_other:
	jmp	dword ptr cs:old21
n21_key:
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	ds
	push	es
	push	ax
	mov	ax,cs
	mov	ds,ax
	mov	al,byte ptr half
	or	al,al
	je	n21_next
	mov	byte ptr half,0
	jmp	short n21_got
n21_next:
	call	event
	cmp	al,0
	je	n21_next
	call	take
n21_got:
	mov	bl,al
	pop	ax
	mov	al,bl
	pop	es
	pop	ds
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	iret

n21_open:
	push	bp
	mov	bp,sp
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	ds
	push	es
	mov	si,dx
	mov	bx,cs
	mov	es,bx
	mov	di,offset rec
	mov	al,'O'
	cmp	ah,3dh
	je	open_1
	mov	al,'C'
open_1:
	cld
	stosb
	mov	cx,15
	sub	bx,bx
open_2:
	mov	al,byte ptr [si]
	or	al,al
	je	open_3
	cmp	al,'.'
	jne	open_4
	mov	ax,word ptr [si+1]	; the graphics driver?
	or	ax,2020h
	cmp	ax,7264h		; 'dr'
	mov	al,'.'
	jne	open_4
	inc	bx
open_4:
	inc	si
open_3:
	stosb
	loop	open_2
	mov	ax,cs
	mov	ds,ax
	push	bx
	call	put_rec
	pop	bx
	or	bx,bx
	je	open_5
	mov	es,word ptr [bp+4]	; the game's code
	call	fix_seeds
open_5:
	cmp	byte ptr seen_open,0
	jne	open_6
	mov	byte ptr seen_open,1
	mov	es,word ptr [bp+4]
	call	fix_herc
open_6:
	call	cover_open
	pop	es
	pop	ds
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	pop	bp
	jmp	dword ptr cs:old21

; Coverage: COVER.BIN lists, for each module, its name (5 letters, then 0), the number of functions
; and their addresses. A breakpoint goes on each when the module is loaded.
n21_close:
	cmp	word ptr cs:pending,0
	jne	close_1
	jmp	dword ptr cs:old21
close_1:
	pushf
	call	dword ptr cs:old21
	push	bp
	mov	bp,sp
	push	ax
	push	bx
	push	cx
	push	si
	push	di
	push	ds
	push	es
	mov	ax,cs
	mov	ds,ax
	mov	es,word ptr [bp+4]
	mov	si,word ptr pending
	mov	word ptr pending,0
	call	plant
	and	word ptr [bp+6],0fffeh
	pop	es
	pop	ds
	pop	di
	pop	si
	pop	cx
	pop	bx
	pop	ax
	pop	bp
	iret

; breakpoints on the functions of the list at si, in segment es
plant:
	mov	cx,word ptr [si+6]
	add	si,8
plant_1:
	mov	di,word ptr [si]
	cmp	byte ptr es:[di],55h
	jne	plant_2
	mov	byte ptr es:[di],0cch
plant_2:
	add	si,2
	loop	plant_1
	ret

; find the list whose name is at di: si, or 0
find_list:
	mov	si,word ptr lists
find_1:
	cmp	byte ptr [si],0
	je	find_none
	sub	bx,bx
find_2:
	mov	al,byte ptr [di+bx]
	and	al,0dfh
	cmp	al,byte ptr [si+bx]
	jne	find_next
	inc	bx
	cmp	bx,5
	jb	find_2
	ret
find_next:
	mov	ax,word ptr [si+6]
	shl	ax,1
	add	si,ax
	add	si,8
	jmp	find_1
find_none:
	sub	si,si
	ret

cover_open:
	cmp	byte ptr covering,0
	je	co_exit
	mov	di,offset rec+1
	call	find_list
	or	si,si
	je	co_exit
	mov	word ptr pending,si
	cmp	byte ptr rooted,0
	jne	co_exit
	mov	byte ptr rooted,1
	mov	di,offset f_root
	call	find_list
	or	si,si
	je	co_exit
	mov	es,word ptr [bp+4]
	call	plant
co_exit:
	ret

new3:
	push	bp
	mov	bp,sp
	push	ax
	push	bx
	push	cx
	push	dx
	push	ds
	push	es
	dec	word ptr [bp+2]
	mov	ax,cs
	mov	ds,ax
	les	bx,dword ptr [bp+2]
	mov	byte ptr es:[bx],55h
	mov	byte ptr rec,'F'
	mov	word ptr rec+1,bx
	call	put_rec
	pop	es
	pop	ds
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	pop	bp
	iret

put_rec:
	mov	dx,offset rec
	mov	cx,16
	mov	bx,word ptr log_fd
	mov	ah,40h
	pushf
	cli
	call	dword ptr old21
	ret

; The game knows a Hercules card by its vertical sync, which dosbox-x doesn't show. Make the test in
; try_herc succeed: mov cx,1388h / in al,dx / and al,80h / cmp al,ah / jne herc_ok
fix_herc:
	sub	di,di
herc_1:
	cmp	word ptr es:[di],88b9h
	jne	herc_2
	cmp	word ptr es:[di+2],0ec13h
	jne	herc_2
	cmp	byte ptr es:[di+8],75h
	jne	herc_2
	mov	byte ptr es:[di+8],0ebh		; jmp
	ret
herc_2:
	inc	di
	cmp	di,0f000h
	jb	herc_1
	ret

; Find the random seeds and the loop counts in the game's code, and set them.
fix_seeds:
	cmp	word ptr seed_ptr+2,0
	jne	fix_done
	sub	di,di
fix_1:
	cmp	word ptr es:[di],0a12eh
	jne	fix_2
	cmp	word ptr es:[di+6],3dbbh
	jne	fix_2
	cmp	byte ptr es:[di+8],76h
	jne	fix_2
	mov	bx,word ptr es:[di+2]
	mov	word ptr seed_ptr,bx
	mov	word ptr seed_ptr+2,es
	mov	word ptr es:[bx+2],1234
	jmp	short fix_3
fix_2:
	inc	di
	cmp	di,0f000h
	jb	fix_1
	jmp	short fix_done
fix_3:
	sub	di,di
	mov	cx,2
	mov	ax,50
fix_4:
	cmp	word ptr es:[di],1f0eh
	jne	fix_5
	cmp	word ptr es:[di+5],8b2eh
	jne	fix_5
	cmp	word ptr es:[di+10],8b2eh
	jne	fix_5
	mov	bx,word ptr es:[di+8]
	mov	word ptr es:[bx],ax
	mov	word ptr es:[bx+2],0
	mov	ax,5
	dec	cx
	je	fix_done
fix_5:
	inc	di
	cmp	di,0f000h
	jb	fix_4
fix_done:
	ret

; Keyboard: ah=1 is there a key, ah=0 take it.
new16:
	cmp	ah,1
	je	n16_poll
	cmp	ah,0
	je	n16_take
	jmp	dword ptr cs:old16
n16_take:
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	ds
	push	es
	mov	ax,cs
	mov	ds,ax
n16_wait:
	call	event
	cmp	al,0
	je	n16_wait
	call	take
	mov	ah,byte ptr half
	mov	byte ptr half,0
	pop	es
	pop	ds
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	iret
n16_poll:
	push	bp
	mov	bp,sp
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	ds
	push	es
	mov	ax,cs
	mov	ds,ax
	inc	word ptr polls
	or	word ptr [bp+6],40h	; zero flag: no key
	cmp	byte ptr half,0
	jne	n16_key
	call	event
	cmp	al,0
	je	n16_exit
n16_key:
	and	word ptr [bp+6],0ffbfh
	mov	ax,1
n16_exit:
	pop	es
	pop	ds
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	bp
	iret

; event: one poll. Returns al=1 if the next event is a key and its turn has come. Waits and the
; mouse are done here.
event:
	cmp	word ptr left,0
	je	ev_turn
	dec	word ptr left
	jmp	short ev_none
ev_turn:
	mov	si,word ptr next
	mov	al,byte ptr script[si]
	cmp	al,1
	je	ev_key
	cmp	al,2
	je	ev_key
	cmp	al,3
	je	ev_wait
	cmp	al,4
	je	ev_move
	cmp	al,5
	je	ev_click
	call	snap			; the end
	mov	ax,4c00h
	int	21h
ev_key:
	mov	al,1
	ret
ev_wait:
	mov	al,byte ptr script+1[si]
	mov	ah,0
	mov	word ptr left,ax
	add	word ptr next,6
ev_none:
	mov	al,0
	ret
ev_move:
	call	snap
	mov	ax,word ptr script+2[si]
	mov	word ptr mouse_x,ax
	mov	ax,word ptr script+4[si]
	mov	word ptr mouse_y,ax
	mov	ax,1
	mov	bx,0
	call	tell
	jmp	short ev_done
ev_click:
	call	snap
	mov	bl,byte ptr script+1[si]
	mov	bh,0
	mov	ax,2
	cmp	bl,2
	jne	ev_left
	mov	ax,8
ev_left:
	push	ax
	call	tell
	pop	ax
	shl	ax,1
	mov	bx,0
	call	tell
ev_done:
	call	advance
	jmp	ev_none

advance:
	add	word ptr next,6
	mov	ax,word ptr script+2
	mov	word ptr left,ax
	ret

; take: the key of the next event is taken. Returns it in al.
take:
	call	snap
	mov	si,word ptr next
	mov	al,byte ptr script+1[si]
	cmp	byte ptr script[si],2
	jne	take_1
	mov	byte ptr half,al
	mov	al,0
take_1:
	push	ax
	call	advance
	pop	ax
	ret

; tell: call the mouse handler: event ax, buttons bx.
tell:
	test	word ptr hmask,ax
	je	tell_1
	cmp	word ptr handler+2,0
	je	tell_1
	mov	cx,word ptr mouse_x
	mov	dx,word ptr mouse_y
	push	si
	push	ds
	push	es
	push	bp
	call	dword ptr handler
	pop	bp
	pop	es
	pop	ds
	pop	si
tell_1:
	ret

; snap: log the event at next, and save the screen.
snap:
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	mov	si,word ptr next
	mov	byte ptr rec,'K'
	mov	ax,word ptr script[si]
	mov	word ptr rec+1,ax
	sub	ax,ax
	mov	es,ax
	mov	al,byte ptr es:[449h]
	mov	byte ptr rec+3,al
	les	bx,dword ptr seed_ptr
	mov	ax,word ptr es:[bx]
	mov	word ptr rec+4,ax
	mov	ax,word ptr es:[bx+2]
	mov	word ptr rec+6,ax
	mov	ax,word ptr es:[bx+4]
	mov	word ptr rec+8,ax
	mov	ax,word ptr polls
	mov	word ptr rec+10,ax
	mov	word ptr rec+12,0
	mov	word ptr rec+14,0
	call	put_rec
	test	word ptr script,2
	jne	snap_done
	cmp	byte ptr rec+3,0dh
	je	snap_ega
	mov	dx,0b800h
	cmp	byte ptr rec+3,6	; the game's number for Hercules
	jne	snap_other
	mov	dx,0b000h
snap_other:
	mov	cx,8000h
	call	put_raw
	jmp	short snap_done
snap_ega:
	mov	dx,3ceh
	in	al,dx
	push	ax
	mov	al,4
	out	dx,al
	inc	dx
	in	al,dx
	push	ax
	mov	al,5
	dec	dx
	out	dx,al
	inc	dx
	in	al,dx
	push	ax
	sub	al,al
	out	dx,al
	sub	bx,bx
snap_plane:
	mov	dx,3ceh
	mov	al,4
	out	dx,al
	inc	dx
	mov	al,bl
	out	dx,al
	push	bx
	mov	dx,0a000h
	mov	cx,8000
	call	put_raw
	pop	bx
	inc	bx
	cmp	bx,4
	jb	snap_plane
	mov	dx,3ceh
	mov	al,5
	out	dx,al
	inc	dx
	pop	ax
	out	dx,al
	dec	dx
	mov	al,4
	out	dx,al
	inc	dx
	pop	ax
	out	dx,al
	dec	dx
	pop	ax
	out	dx,al
snap_done:
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	ret

; put_raw: cx bytes from segment dx.
put_raw:
	mov	bx,word ptr raw_fd
	push	ds
	push	cs
	pop	es
	mov	ds,dx
	sub	dx,dx
	mov	ah,40h
	pushf
	cli
	call	dword ptr es:old21
	pop	ds
	ret

; The mouse.
	nop
new33:
	nop
	cmp	ax,0
	je	m_reset
	cmp	ax,3
	je	m_where
	cmp	ax,0ch
	je	m_set
	cmp	ax,14h
	je	m_swap
	iret
m_reset:
	mov	ax,word ptr cs:script
	and	ax,1
	neg	ax
	mov	bx,2
	iret
m_where:
	mov	bx,0
	mov	cx,word ptr cs:mouse_x
	mov	dx,word ptr cs:mouse_y
	iret
m_set:
	mov	word ptr cs:hmask,cx
	mov	word ptr cs:handler,dx
	mov	word ptr cs:handler+2,es
	iret
m_swap:
	push	word ptr cs:hmask
	push	word ptr cs:handler
	push	word ptr cs:handler+2
	mov	word ptr cs:hmask,cx
	mov	word ptr cs:handler,dx
	mov	word ptr cs:handler+2,es
	pop	es
	pop	dx
	pop	cx
	iret

	dw	256 dup (0)
stack_end	dw	0
vectors	dw	512 dup (0)
SCRIPT_MAX	equ	40000
COVER_MAX	equ	4000
script	dw	0
codeseg	ends
	end
