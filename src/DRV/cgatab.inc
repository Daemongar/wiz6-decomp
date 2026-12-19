; cgatab.inc: Tables for two bits per dot. The same for CGA and Hercules.

; Each byte with its four dots in opposite order, to draw mirrored.
mirror	db	0,40h,80h,0c0h,10h,50h,90h,0d0h,20h,60h,0a0h,0e0h,30h,70h,0b0h,0f0h
	db	4,44h,84h,0c4h,14h,54h,94h,0d4h,24h,64h,0a4h,0e4h,34h,74h,0b4h,0f4h
	db	8,48h,88h,0c8h,18h,58h,98h,0d8h,28h,68h,0a8h,0e8h,38h,78h,0b8h,0f8h
	db	0ch,4ch,8ch,0cch,1ch,5ch,9ch,0dch,2ch,6ch,0ach,0ech,3ch,7ch,0bch,0fch
	db	1,41h,81h,0c1h,11h,51h,91h,0d1h,21h,61h,0a1h,0e1h,31h,71h,0b1h,0f1h
	db	5,45h,85h,0c5h,15h,55h,95h,0d5h,25h,65h,0a5h,0e5h,35h,75h,0b5h,0f5h
	db	9,49h,89h,0c9h,19h,59h,99h,0d9h,29h,69h,0a9h,0e9h,39h,79h,0b9h,0f9h
	db	0dh,4dh,8dh,0cdh,1dh,5dh,9dh,0ddh,2dh,6dh,0adh,0edh,3dh,7dh,0bdh,0fdh
	db	2,42h,82h,0c2h,12h,52h,92h,0d2h,22h,62h,0a2h,0e2h,32h,72h,0b2h,0f2h
	db	6,46h,86h,0c6h,16h,56h,96h,0d6h,26h,66h,0a6h,0e6h,36h,76h,0b6h,0f6h
	db	0ah,4ah,8ah,0cah,1ah,5ah,9ah,0dah,2ah,6ah,0aah,0eah,3ah,7ah,0bah,0fah
	db	0eh,4eh,8eh,0ceh,1eh,5eh,9eh,0deh,2eh,6eh,0aeh,0eeh,3eh,7eh,0beh,0feh
	db	3,43h,83h,0c3h,13h,53h,93h,0d3h,23h,63h,0a3h,0e3h,33h,73h,0b3h,0f3h
	db	7,47h,87h,0c7h,17h,57h,97h,0d7h,27h,67h,0a7h,0e7h,37h,77h,0b7h,0f7h
	db	0bh,4bh,8bh,0cbh,1bh,5bh,9bh,0dbh,2bh,6bh,0abh,0ebh,3bh,7bh,0bbh,0fbh
	db	0fh,4fh,8fh,0cfh,1fh,5fh,9fh,0dfh,2fh,6fh,0afh,0efh,3fh,7fh,0bfh,0ffh

; The 16 colors of the text as a pattern of CGA dots: a word for one line of a character.
colors	dw	0,0ffffh,5555h,0aaaah,0aaaah,0ffffh,0ffffh,5555h,0aaaah,5555h
	dw	0aaaah,0aaaah,0aaaah,0aaaah,5555h,5555h
