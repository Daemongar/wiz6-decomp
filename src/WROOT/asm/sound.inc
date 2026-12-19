; sound.inc: Sample player. A timer interrupt puts one sample after another on the PC speaker, an
; AdLib card or a sound chip with a D/A port, while the game goes on. The interrupt
; routines get their position and step by having their own instructions patched.

; player(off, seg, start, end, slow, volume, mode)
;   [bp+4] off, [bp+6] seg      the samples: 8 bits, unsigned
;   [bp+8] start, [bp+10] end
;   [bp+12] slow                sample rate = 16572 * (255 - slow) / 256; set up: port
;   [bp+14] volume              0 = only wait for the end of the last sound
;   [bp+16] mode                0ffh set up, else bits: 1 wait for the end, 2 don't cut off
;                               the sound before
;   [bp+17] device              only to set up: 0 speaker, 1 or 4 AdLib, 2 or 3 chip at port
player:
	push	bp
	mov	bp,sp
	push	di
	push	si
	push	es
	push	ds
	push	dx
	push	bx
	cmp	byte ptr [bp+16],0ffh
	je	setup
	mov	al,byte ptr cs:device	; the device chosen at set up
	mov	byte ptr [bp+17],al
	jmp	play

; Set up: see how fast the machine is, then prepare the device.
setup:
	mov	ah,0
	int	13h			; reset the disk drives: no disk interrupts now
	xor	ax,ax
	mov	es,ax
	in	al,21h
	mov	byte ptr cs:old_mask,al
	mov	al,0feh			; leave only the timer on
	out	21h,al
	mov	byte ptr cs:cpu_class,0
	cli
	xor	ax,ax
	mov	es,ax
	mov	di,20h
	mov	ax,word ptr es:[di]
	mov	word ptr cs:old_isr,ax
	mov	ax,offset tick_isr
	stosw
	mov	ax,word ptr es:[di]
	mov	word ptr cs:old_isr_seg,ax
	mov	ax,cs
	stosw
	sti
	mov	byte ptr cs:very_fast,0ffh

; Count how often this loop runs in one tick. A bug that works: patch_spk isn't the
; counter, tick_isr counts in levels. But tick_isr doesn't save ax, so after a tick ax is
; 20h, and the compare fails after all.
	mov	ax,word ptr cs:patch_spk+1
wait_tick:
	cmp	ax,word ptr cs:patch_spk+1
	je	wait_tick
	mov	ax,word ptr cs:patch_spk+1
	xor	cx,cx
count_tick:
	inc	cx
	je	count_done
	cmp	ax,word ptr cs:patch_spk+1
	je	count_tick
	cmp	cx,8000h
	ja	tick_2
	mov	byte ptr cs:very_fast,0
tick_2:
	cmp	cx,4500h
	ja	count_done
	inc	byte ptr cs:cpu_class
	cmp	cx,1000h
	inc	byte ptr cs:cpu_class	; no jump after the cmp, so there is no class 1
count_done:
	cli
	mov	ax,0
	mov	es,ax
	mov	di,20h
	mov	ax,word ptr cs:old_isr
	stosw
	mov	ax,word ptr cs:old_isr_seg
	stosw
	sti
	mov	al,byte ptr cs:old_mask
	out	21h,al
	mov	al,byte ptr [bp+17]
	mov	byte ptr cs:device,al
	cmp	al,4
	je	device_4
	cmp	al,3
	je	setup_chip
	cmp	al,2
	jne	not_chip
setup_chip:
	mov	ax,word ptr [bp+12]
	mov	word ptr cs:chip_reg,ax
	inc	ax
	mov	word ptr cs:chip_data,ax
	inc	ax
	cmp	byte ptr [bp+17],2
	je	chip_port
	add	ax,0dh
	dec	byte ptr [bp+17]
chip_port:
	mov	word ptr cs:chip_dac,ax

; Device 2 and 3: an AY-3-8910 chip, whose I/O port B or A feeds a converter.
	mov	dx,word ptr cs:chip_reg
	mov	al,7			; register 7: both ports are outputs
	out	dx,al
	mov	dx,word ptr cs:chip_data
	in	al,dx
	or	al,0c0h
	out	dx,al
	mov	dx,word ptr cs:chip_reg
	mov	al,0ah			; register 10: volume of channel C
	out	dx,al
	mov	dx,word ptr cs:chip_data
	in	al,dx
	or	al,10h
	out	dx,al
	mov	dx,word ptr cs:chip_reg
	mov	al,0fh			; register 15: port B at half level
	out	dx,al
	mov	dx,word ptr cs:chip_data
	mov	al,70h
	out	dx,al
	mov	dx,word ptr cs:chip_reg
	mov	al,0eh			; register 14: port A
	out	dx,al
	mov	dx,word ptr cs:chip_data
	mov	al,80h
	out	dx,al
	jmp	play_exit
not_chip:
	cmp	byte ptr [bp+17],1
	je	setup_done
	jmp	setup_done
device_4:
	mov	byte ptr cs:device,1
setup_done:
	jmp	play_exit
play:
	cmp	byte ptr [bp+14],0
	jne	play_it
wait_last:
	test	byte ptr cs:sound_done,0ffh
	je	wait_last
	jmp	last_done
play_it:
	test	byte ptr [bp+16],2
	je	play_now
	test	byte ptr cs:sound_done,0ffh
	jne	play_now
	jmp	play_exit
play_now:
	test	byte ptr cs:sound_done,0ffh
	jne	take_timer
	jmp	take_done
take_timer:
	in	al,21h
	mov	byte ptr cs:old_mask,al
	cli
	xor	ax,ax
	mov	es,ax
	mov	di,20h
	mov	ax,word ptr es:[di]
	mov	word ptr cs:old_isr,ax

; Pick the interrupt routine. Slow machines (cpu_class 2) get the short ones, which keep
; their state in registers while the program waits in slow_wait.
	mov	dx,offset spk_fast
	cmp	byte ptr [bp+17],0
	je	pick_class
	mov	dx,offset adlib_fast
	cmp	byte ptr [bp+17],1
	je	pick_class
	mov	dx,offset chip_fast
pick_class:
	test	byte ptr cs:cpu_class,2
	jne	set_isr
	mov	dx,offset spk_isr
	cmp	byte ptr cs:very_fast,0
	je	pick_back
	mov	dx,offset spkw_isr
pick_back:
	cmp	byte ptr [bp+17],0
	je	set_isr
	mov	dx,offset adlib_isr
	cmp	byte ptr [bp+17],1
	je	set_isr
	mov	dx,offset chip_isr
set_isr:
	mov	ax,dx
	stosw
	mov	ax,word ptr es:[di]
	mov	word ptr cs:old_isr_seg,ax
	mov	ax,cs
	stosw
take_done:
	cmp	byte ptr cs:device,0
	jne	speaker_on
	in	al,61h
	or	al,3			; speaker on, driven by timer 2
	out	61h,al
speaker_on:
	call	make_levels
	mov	al,90h			; timer 2: one shot, low byte
	out	43h,al
	call	io_delay
	mov	al,0
	out	42h,al
	mov	al,34h			; timer 0: rate generator
	out	43h,al
	call	io_delay
	in	al,40h
	mov	ah,al
	call	io_delay
	in	al,40h
	xchg	ah,al
	mov	word ptr cs:old_count,ax	; never read
	mov	al,34h
	out	43h,al
	mov	al,48h			; 16572 Hz, or twice that on a fast machine
	test	byte ptr cs:cpu_class,0ffh
	jne	set_rate
	mov	al,24h
set_rate:
	out	40h,al
	call	io_delay
	xor	al,al
	out	40h,al
	mov	al,0feh
	out	21h,al

; Let the samples end exactly at the end of a segment, so that the carry of the
; position shows the end.
	mov	ax,word ptr [bp+4]
	add	ax,word ptr [bp+10]
	mov	cl,4
	shr	ax,cl
	add	ax,word ptr [bp+6]
	sub	ax,1000h
	mov	es,ax
	mov	ds,ax
	mov	word ptr cs:patch_spk+1,ax
	mov	word ptr cs:spkw_seg+1,ax
	mov	word ptr cs:adlib_seg+1,ax
	mov	word ptr cs:chip_seg+1,ax
	mov	ax,word ptr [bp+10]
	sub	ax,word ptr [bp+8]
	neg	ax
	and	al,0feh
	mov	di,ax
	mov	bx,ax
	mov	word ptr cs:spk_pos+1,ax
	mov	word ptr cs:spkw_pos+1,ax
	mov	word ptr cs:adlib_pos+1,ax
	mov	word ptr cs:chip_pos+1,ax
	mov	al,0ffh
	sub	al,byte ptr [bp+12]
	test	byte ptr cs:cpu_class,0ffh
	jne	set_step
	shr	al,1
set_step:
	mov	byte ptr cs:spk_step+5,al
	mov	byte ptr cs:spkw_step+5,al
	mov	byte ptr cs:spk_fstep+2,al
	mov	byte ptr cs:adlib_step+5,al
	mov	byte ptr cs:adlib_fstep+2,al
	mov	byte ptr cs:chip_step+5,al
	mov	byte ptr cs:chip_fstep+2,al
	mov	ax,ss
	mov	word ptr cs:old_ss,ax	; never read
	mov	ax,cs
	mov	ds,ax
	mov	bx,offset levels
	mov	byte ptr cs:sound_done,0
	test	byte ptr cs:cpu_class,2
	je	in_back
	mov	al,0feh
	out	21h,al
	mov	ax,es
	mov	ds,ax
	mov	dx,42h
	mov	cx,20b0h
	sti
slow_wait:
	hlt
	sti
	test	byte ptr cs:sound_done,0ffh
	je	slow_wait
	mov	al,byte ptr cs:old_mask
	out	21h,al
	jmp	play_exit
in_back:
	mov	al,0feh
	out	21h,al
	mov	al,byte ptr cs:old_mask
	and	al,0feh
	out	21h,al
	sti
	test	byte ptr [bp+16],1
	je	play_exit
wait_end:
	hlt
	test	byte ptr cs:sound_done,0ffh
	je	wait_end
play_exit:
	pop	bx
	pop	dx
	pop	ds
	pop	es
	pop	si
	pop	di
	pop	bp
	sti
	ret

; A short pause between accesses to a chip.
io_delay:
	jmp	io_delay_1
io_delay_1:
	ret
last_done:
	test	byte ptr cs:sound_done,0ffh
	jne	play_exit
	call	sound_off		; not reached: sound_done was just tested
	mov	al,byte ptr cs:old_mask
	out	21h,al
	jmp	play_exit

	db	0,0
device	db	0
chip_reg	dw	220h		; register number (220h: the usual address)
chip_data	dw	221h		; register contents
chip_dac	dw	222h		; the port that gets the samples
old_mask	db	0		; interrupt mask before
old_ss	dw	0
cpu_class	db	0		; 0 fast, 2 slow
	db	0
volume	db	0
bias	db	0		; taken off each level
sound_done	db	255		; 0ffh = nothing is playing

; AdLib: start a tone, stop its wave at the peak by setting the frequency to 0, then use
; the volume register as a D/A converter.
adlib_setup:
	mov	al,36h
	out	43h,al
	xor	ax,ax
	out	40h,al
	out	40h,al
	mov	ax,2021h
	call	adlib_write
	mov	ax,60f0h
	call	adlib_write
	mov	ax,80f0h
	call	adlib_write
	mov	ax,0c001h
	call	adlib_write
	mov	ax,0e000h
	call	adlib_write
	mov	ax,433fh
	call	adlib_write
	mov	ax,0b000h
	call	adlib_write
	mov	ax,0a000h
	call	adlib_write
	mov	bl,byte ptr [bp+14]
	mov	bh,0
	shl	bx,1
	add	bl,byte ptr [bp+14]
	adc	bh,0
	mov	ah,0a0h
	mov	al,bl
	call	adlib_write
	mov	ax,0b02ch
	add	al,bh
	adc	ah,0
	call	adlib_write
	cli
	mov	al,0
	out	43h,al
	in	al,40h
	mov	bl,al
	in	al,40h
	mov	bh,al
adlib_peak:
	mov	al,0
	out	43h,al
	in	al,40h
	mov	cl,al
	in	al,40h
	mov	ch,al
	neg	cx
	add	cx,bx
	cmp	cx,952h			; 2 ms
	jb	adlib_peak
	mov	ax,0b020h
	call	adlib_write
	mov	ax,0a000h
	call	adlib_write
	mov	dx,388h
	mov	al,40h			; from now on every write to 389h sets the volume
	out	dx,al
	call	adlib_short
	mov	al,0
	inc	dx
	out	dx,al
	call	adlib_long
	ret

; Fill the table levels[] for the volume. The table in the file is the one for AdLib,
; whose volume is logarithmic, and stays as it is.
make_levels:
	cmp	byte ptr [bp+17],2
	je	levels_dac
	cmp	byte ptr [bp+17],3
	je	levels_dac
	cmp	byte ptr cs:device,1
	jne	levels_spk
	jmp	adlib_setup
levels_spk:
	mov	ah,0
	mov	al,byte ptr [bp+14]
	cmp	al,49h
	jb	bias_set
	sub	al,49h
	shr	al,1
	mov	ah,al
bias_set:
	mov	byte ptr cs:bias,ah
	test	byte ptr cs:cpu_class,0ffh
	jne	bias_ok
	shr	byte ptr [bp+14],1
	shr	byte ptr cs:bias,1
bias_ok:
	mov	bx,offset levels
	xor	cl,cl
	mov	al,byte ptr [bp+14]
	mov	byte ptr cs:volume,al
spk_level:
	mov	al,byte ptr [bp+14]
	mul	cl
	sub	ah,byte ptr cs:bias
	js	spk_low
	cmp	ah,byte ptr cs:volume
	jb	spk_store
	mov	ah,byte ptr cs:volume
	jmp	spk_store
spk_low:
	mov	ah,0
spk_store:
	inc	ah
	mov	byte ptr cs:[bx],ah
	inc	bx
	inc	cl
	jne	spk_level
	ret
levels_dac:
	mov	bx,offset levels
	xor	cl,cl
	mov	al,byte ptr [bp+14]
	mov	dl,al
	shr	al,1			; no effect
	shr	al,1
dac_level:
	mov	al,dl
	mul	cl
	mov	byte ptr cs:[bx],ah
	inc	bx
	inc	cl
	jne	dac_level
	ret

; Timer interrupt while measuring.
tick_isr:
	inc	word ptr cs:levels
	mov	al,20h
	out	20h,al
	iret

; Write al to AdLib register ah.
adlib_write:
	mov	dx,388h
	xchg	al,ah
	out	dx,al
	call	adlib_short
	inc	dx
	xchg	al,ah
	out	dx,al
	call	adlib_long
	ret

; Pauses the AdLib needs: after the data, and after the register number.
adlib_long:
	push	ax
	push	cx
	push	dx
	mov	dx,388h
	mov	cx,23
adlib_long_1:
	in	al,dx
	loop	adlib_long_1
	pop	dx
	pop	cx
	pop	ax
	ret

adlib_short:
	push	ax
	push	cx
	push	dx
	mov	dx,388h
	mov	cx,4
adlib_short_1:
	in	al,dx
	loop	adlib_short_1
	pop	dx
	pop	cx
	pop	ax
	ret

; AdLib, in the background.
adlib_isr:
	push	ax
	push	ds
	push	dx
	push	bx
adlib_seg	label	byte
	mov	ax,0
	mov	ds,ax
adlib_pos	label	byte
	mov	al,byte ptr ds:[0]
	mov	dx,389h
	mov	bx,offset levels
	xlat	byte ptr cs:[bx]
	out	dx,al
adlib_step	label	byte
	add	byte ptr cs:fraction,80h
	adc	word ptr cs:adlib_pos+1,0
	jb	isr_end
	mov	al,20h
	out	20h,al
	pop	bx
	pop	dx
	pop	ds
	pop	ax
	iret

; End of the sound, for the routines that save four registers.
isr_end:
	call	sound_off
	mov	al,byte ptr cs:old_mask
	out	21h,al
	mov	al,20h
	out	20h,al
	pop	bx
	pop	dx
	pop	ds
	pop	ax
	iret

; AdLib, while the program waits: di is the position, ah the fraction.
adlib_fast:
	mov	al,byte ptr [di]
	mov	dx,389h
	mov	bx,offset levels
	xlat	byte ptr cs:[bx]
	out	dx,al
adlib_fstep	label	byte
	add	ah,80h
	adc	di,0
	jb	fast_end
	mov	al,20h
	out	20h,al
	iret

; Sound chip, in the background.
chip_isr:
	push	ax
	push	ds
	push	dx
	push	bx
chip_seg	label	byte
	mov	ax,0
	mov	ds,ax
chip_pos	label	byte
	mov	al,byte ptr ds:[0]
	mov	dx,word ptr cs:chip_dac
	mov	bx,offset levels
	xlat	byte ptr cs:[bx]
	out	dx,al
chip_step	label	byte
	add	byte ptr cs:fraction,80h
	adc	word ptr cs:chip_pos+1,0
	jb	isr_end
	mov	al,20h
	out	20h,al
	pop	bx
	pop	dx
	pop	ds
	pop	ax
	iret

; Sound chip, while the program waits.
chip_fast:
	mov	al,byte ptr [di]
	mov	dx,word ptr cs:chip_dac
	mov	bx,offset levels
	xlat	byte ptr cs:[bx]
	out	dx,al
chip_fstep	label	byte
	add	ah,80h
	adc	di,0
	jb	fast_end
	mov	al,20h
	out	20h,al
	iret
fast_end:
	call	sound_off
	mov	al,20h
	out	20h,al
	iret

	db	0

; Speaker, while the program waits: cl, ch, bx and dx are set up by the player. Timer 2
; makes a pulse as long as the level at every interrupt.
spk_fast:
	cli
	mov	al,byte ptr [di]
	xlat	byte ptr cs:[bx]
	mov	cl,al
	mov	al,0b0h
	out	43h,al
	mov	al,cl
	out	dx,al
	xor	al,al
	out	dx,al
spk_fstep	label	byte
	add	ah,80h
	adc	di,0
	jb	spk_fend
	mov	al,ch
	out	20h,al
	iret
spk_fend:
	call	sound_off
	mov	al,20h
	out	20h,al
	iret

; End of the sound: speaker off, timer back to 18.2 Hz, old interrupt routine back.
sound_off:
	in	al,61h
	and	al,0feh
	out	61h,al
	mov	al,36h
	out	43h,al
	call	io_delay
	mov	ax,0
	out	40h,al
	call	io_delay
	mov	al,ah
	out	40h,al
	push	di
	push	es
	push	ds
	push	dx
	cli
	mov	ax,0
	mov	es,ax
	mov	di,20h
	mov	ax,word ptr cs:old_isr
	stosw
	mov	ax,word ptr cs:old_isr_seg
	stosw
	mov	byte ptr cs:sound_done,0ffh
	pop	dx
	pop	ds
	pop	es
	pop	di
	ret

fraction	db	0		; of the position, in the routines that save registers
old_isr_seg	dw	0
old_isr	dw	0
old_count	dw	0
very_fast	db	0		; 0ffh = the tick loop ran more than 8000h times
	db	0

; Speaker, in the background, for very fast machines: one more pause.
spkw_isr:
	push	ax
	push	ds
	push	bx
spkw_seg	label	byte
	mov	ax,0
	mov	ds,ax
	mov	ax,20b0h
	out	43h,al
spkw_pos	label	byte
	mov	al,byte ptr ds:[0]
	mov	bx,offset levels
	xlat	byte ptr cs:[bx]
	out	42h,al
	jmp	spkw_isr_1
spkw_isr_1:
	xor	al,al
	out	42h,al
spkw_step	label	byte
	add	byte ptr cs:fraction,80h
	adc	word ptr cs:spkw_pos+1,0
	jb	spk_end
	mov	al,ah
	out	20h,al
	pop	bx
	pop	ds
	pop	ax
	iret

; Speaker, in the background.
spk_isr:
	push	ax
	push	ds
	push	bx
patch_spk	label	byte
	mov	ax,0
	mov	ds,ax
	mov	ax,20b0h
	out	43h,al
spk_pos	label	byte
	mov	al,byte ptr ds:[0]
	mov	bx,offset levels
	xlat	byte ptr cs:[bx]
	out	42h,al
	xor	al,al
	out	42h,al
spk_step	label	byte
	add	byte ptr cs:fraction,80h
	adc	word ptr cs:spk_pos+1,0
	jb	spk_end
	mov	al,ah
	out	20h,al
	pop	bx
	pop	ds
	pop	ax
	iret
spk_end:
	call	sound_off
	mov	al,byte ptr cs:old_mask
	out	21h,al
	mov	al,20h
	out	20h,al
	pop	bx
	pop	ds
	pop	ax
	iret

	db	0
levels	db	63,62,54,50,46,44,42,40,38,37,36,35,34,33,32,31		; what to send for each sample value
	db	30,30,29,28,28,27,27,26,26,25,25,24,24,23,23,23
	db	22,22,22,21,21,21,20,20,20,19,19,19,19,18,18,18
	db	18,17,17,17,17,17,16,16,16,16,15,15,15,15,15,15
	db	14,14,14,14,14,13,13,13,13,13,13,12,12,12,12,12
	db	12,12,11,11,11,11,11,11,11,10,10,10,10,10,10,10
	db	10,10,9,9,9,9,9,9,9,9,8,8,8,8,8,8
	db	8,8,8,8,7,7,7,7,7,7,7,7,7,7,6,6
	db	6,6,6,6,6,6,6,6,6,6,5,5,5,5,5,5
	db	5,5,5,5,5,5,4,4,4,4,4,4,4,4,4,4
	db	4,4,4,3,3,3,3,3,3,3,3,3,3,3,3,3
	db	3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2
	db	2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1
	db	1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
